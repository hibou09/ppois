#pragma once
#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "exceptions.hpp"
#include "people.hpp"
#include "tasks.hpp"

namespace gamedev {

// Описание: Коммит в репозитории
class Commit {
    std::string hash_;
    std::shared_ptr<Programmer> author_;
    std::string message_;
    int linesChanged_;

public:
    Commit(std::string hash, std::shared_ptr<Programmer> author, std::string message, int linesChanged)
        : hash_(std::move(hash)), author_(std::move(author)), message_(std::move(message)), linesChanged_(linesChanged) {
        if (!author_ || message_.empty() || linesChanged_ < 0) throw InvalidProjectDataException("Некорректный коммит");
    }
    const std::string& hash() const { return hash_; }
    std::shared_ptr<Programmer> author() const { return author_; }
    const std::string& message() const { return message_; }
    int linesChanged() const { return linesChanged_; }
    bool isLarge() const { return linesChanged_ > 500; }
    std::string summary() const { return hash_.substr(0, 7) + " " + message_; }
};

// Описание: Репозиторий системы контроля версий
class Repository {
    std::string name_;
    std::string currentBranch_;
    std::vector<std::string> branches_;
    std::vector<Commit> commits_;

public:
    explicit Repository(std::string name) : name_(std::move(name)), currentBranch_("main"), branches_{"main"} {
        if (name_.empty()) throw InvalidProjectDataException("Пустое имя репозитория");
    }
    const std::string& name() const { return name_; }
    const std::string& currentBranch() const { return currentBranch_; }
    int commitCount() const { return static_cast<int>(commits_.size()); }
    int branchCount() const { return static_cast<int>(branches_.size()); }
    bool hasBranch(const std::string& b) const { return std::find(branches_.begin(), branches_.end(), b) != branches_.end(); }
    const Commit& commit(std::shared_ptr<Programmer> author, const std::string& message, int lines) {
        std::string hash = std::to_string(std::hash<std::string>{}(message + std::to_string(commits_.size())));
        while (hash.size() < 7) hash += "0";
        commits_.emplace_back(hash, std::move(author), message, lines);
        return commits_.back();
    }
    void createBranch(const std::string& b) {
        if (b.empty() || hasBranch(b)) throw InvalidProjectDataException("Некорректное имя ветки");
        branches_.push_back(b);
    }
    void checkout(const std::string& b) {
        if (!hasBranch(b)) throw InvalidProjectDataException("Ветка не найдена");
        currentBranch_ = b;
    }
    void mergeBranch(const std::string& b) {
        if (!hasBranch(b) || b == currentBranch_) throw InvalidProjectDataException("Нельзя слить эту ветку");
        branches_.erase(std::remove(branches_.begin(), branches_.end(), b), branches_.end());
    }
    int commitsBy(int employeeId) const {
        return static_cast<int>(std::count_if(commits_.begin(), commits_.end(),
                                              [employeeId](const Commit& c) { return c.author()->id() == employeeId; }));
    }
    int totalLinesChanged() const {
        int sum = 0;
        for (const auto& c : commits_) sum += c.linesChanged();
        return sum;
    }
};

// Описание: Результат сборки билда игры
class Build {
    int number_;
    std::string platform_;
    std::string version_;
    double durationSec_;

public:
    Build(int number = 0, std::string platform = "none", std::string version = "0.0.0", double durationSec = 0)
        : number_(number), platform_(std::move(platform)), version_(std::move(version)), durationSec_(durationSec) {}
    int number() const { return number_; }
    const std::string& platform() const { return platform_; }
    const std::string& version() const { return version_; }
    double durationSec() const { return durationSec_; }
    std::string label() const { return platform_ + "-" + version_ + "#" + std::to_string(number_); }
    bool isFast() const { return durationSec_ < 300; }
    bool isValid() const { return number_ > 0 && !platform_.empty(); }
};

// Описание: Система сборки: собирает билды из репозитория
class BuildSystem {
    std::shared_ptr<Repository> repo_;
    std::vector<std::string> platforms_;
    int buildsRun_;

public:
    explicit BuildSystem(std::shared_ptr<Repository> repo) : repo_(std::move(repo)), platforms_{"PC"}, buildsRun_(0) {
        if (!repo_) throw InvalidProjectDataException("Не задан репозиторий");
    }
    int buildsRun() const { return buildsRun_; }
    void addPlatform(const std::string& p) {
        if (p.empty() || supports(p)) throw InvalidProjectDataException("Некорректная платформа");
        platforms_.push_back(p);
    }
    bool supports(const std::string& p) const { return std::find(platforms_.begin(), platforms_.end(), p) != platforms_.end(); }
    double estimateDuration(const std::string& platform) const {
        if (!supports(platform)) throw BuildFailedException("Платформа не поддерживается: " + platform);
        return 60.0 + repo_->totalLinesChanged() * 0.05;
    }
    Build build(const std::string& platform, const BugTracker& tracker) {
        double duration = estimateDuration(platform);
        if (repo_->commitCount() == 0) throw BuildFailedException("Репозиторий пуст");
        if (tracker.criticalOpen() > 0) throw BuildFailedException("Есть критические баги");
        ++buildsRun_;
        std::string version = "0." + std::to_string(repo_->commitCount()) + "." + std::to_string(buildsRun_);
        return Build(buildsRun_, platform, version, duration);
    }
};

// Описание: Релиз игры, основанный на собранном билде
class Release {
    std::string version_;
    Build build_;
    std::vector<std::string> notes_;
    bool published_;
    int day_;

public:
    explicit Release(const Build& build) : version_(build.version()), build_(build), published_(false), day_(-1) {
        if (!build.isValid()) throw InvalidProjectDataException("Некорректный билд для релиза");
    }
    const std::string& version() const { return version_; }
    bool isPublished() const { return published_; }
    int day() const { return day_; }
    const Build& build() const { return build_; }
    void addNote(const std::string& note) {
        if (note.empty()) throw InvalidProjectDataException("Пустая заметка");
        if (published_) throw InvalidTaskStateException("Релиз уже опубликован");
        notes_.push_back(note);
    }
    void publish(int today) {
        if (published_) throw InvalidTaskStateException("Релиз уже опубликован");
        if (notes_.empty()) throw InvalidTaskStateException("Нет заметок к релизу");
        published_ = true;
        day_ = today;
    }
    std::string changelog() const {
        std::string out = "v" + version_ + "\n";
        for (const auto& n : notes_) out += " - " + n + "\n";
        return out;
    }
};

}  // namespace gamedev

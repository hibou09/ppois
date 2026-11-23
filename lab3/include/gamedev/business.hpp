#pragma once
#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include "assets.hpp"
#include "devops.hpp"
#include "exceptions.hpp"
#include "gameplay.hpp"
#include "people.hpp"
#include "tasks.hpp"

namespace gamedev {

// Описание: Отзыв игрока о игре
class PlayerReview {
    std::string author_;
    int rating_;
    std::string text_;
    bool recommended_;

public:
    PlayerReview(std::string author, int rating, std::string text)
        : author_(std::move(author)), rating_(rating), text_(std::move(text)), recommended_(rating >= 4) {
        if (author_.empty() || rating_ < 1 || rating_ > 5) throw InvalidProjectDataException("Некорректный отзыв");
    }
    const std::string& author() const { return author_; }
    int rating() const { return rating_; }
    const std::string& text() const { return text_; }
    bool isRecommended() const { return recommended_; }
    bool isPositive() const { return rating_ >= 4; }
    bool isDetailed() const { return text_.size() > 50; }
};

// Описание: Страница игры в магазине приложений: цена, продажи, отзывы
class StoreListing {
    std::string title_;
    double price_;
    int copiesSold_;
    std::vector<PlayerReview> reviews_;

public:
    StoreListing(std::string title, double price) : title_(std::move(title)), price_(price), copiesSold_(0) {
        if (title_.empty() || price_ < 0) throw InvalidProjectDataException("Некорректная страница игры");
    }
    const std::string& title() const { return title_; }
    double price() const { return price_; }
    int copiesSold() const { return copiesSold_; }
    double revenue() const { return price_ * copiesSold_; }
    void sell(int copies) {
        if (copies <= 0) throw InvalidProjectDataException("Некорректное число копий");
        copiesSold_ += copies;
    }
    void setPrice(double p) {
        if (p < 0) throw InvalidProjectDataException("Отрицательная цена");
        price_ = p;
    }
    void addReview(const PlayerReview& r) { reviews_.push_back(r); }
    int reviewCount() const { return static_cast<int>(reviews_.size()); }
    double averageRating() const {
        if (reviews_.empty()) return 0.0;
        double s = 0;
        for (const auto& r : reviews_) s += r.rating();
        return s / reviews_.size();
    }
    double positiveShare() const {
        if (reviews_.empty()) return 0.0;
        int pos = static_cast<int>(std::count_if(reviews_.begin(), reviews_.end(), [](const PlayerReview& r) { return r.isPositive(); }));
        return static_cast<double>(pos) / reviews_.size();
    }
};

// Описание: Маркетинговая кампания с бюджетом и охватом
class MarketingCampaign {
    std::string name_;
    Budget budget_;
    long reach_;
    double costPerThousand_;

public:
    MarketingCampaign(std::string name, double budget, double costPerThousand)
        : name_(std::move(name)), budget_(budget), reach_(0), costPerThousand_(costPerThousand) {
        if (name_.empty() || costPerThousand_ <= 0) throw InvalidProjectDataException("Некорректная кампания");
    }
    const std::string& name() const { return name_; }
    long reach() const { return reach_; }
    const Budget& budget() const { return budget_; }
    long run(double spend) {
        budget_.spend(spend);
        long gained = static_cast<long>(spend / costPerThousand_ * 1000);
        reach_ += gained;
        return gained;
    }
    long expectedBuyers(double conversion) const {
        if (conversion < 0 || conversion > 1) throw InvalidProjectDataException("Конверсия должна быть в [0, 1]");
        return static_cast<long>(reach_ * conversion);
    }
    double costPerReach() const { return reach_ == 0 ? 0.0 : budget_.spent() / reach_; }
};

// Описание: Издательский контракт с долей выручки
class PublishingContract {
    std::string publisherName_;
    double royaltyShare_;
    double advance_;
    bool signed_;

public:
    PublishingContract(std::string publisherName, double royaltyShare, double advance)
        : publisherName_(std::move(publisherName)), royaltyShare_(royaltyShare), advance_(advance), signed_(false) {
        if (publisherName_.empty() || royaltyShare_ < 0 || royaltyShare_ > 1 || advance_ < 0)
            throw InvalidProjectDataException("Некорректный контракт");
    }
    const std::string& publisherName() const { return publisherName_; }
    double royaltyShare() const { return royaltyShare_; }
    double advance() const { return advance_; }
    bool isSigned() const { return signed_; }
    void sign() {
        if (signed_) throw InvalidTaskStateException("Контракт уже подписан");
        signed_ = true;
    }
    double publisherCut(double revenue) const { return signed_ ? revenue * royaltyShare_ : 0.0; }
    double developerIncome(double revenue) const { return signed_ ? revenue - publisherCut(revenue) + advance_ : revenue; }
};

// Описание: Игровой проект — агрегат всех подсистем разработки
class GameProject {
    std::string title_;
    std::string genre_;
    Budget budget_;
    std::shared_ptr<Team> team_;
    std::shared_ptr<Backlog> backlog_;
    std::shared_ptr<BugTracker> bugs_;
    std::shared_ptr<AssetLibrary> assets_;
    std::shared_ptr<Repository> repo_;
    Schedule schedule_;
    int day_;

public:
    GameProject(std::string title, std::string genre, double budget, std::shared_ptr<Team> team)
        : title_(std::move(title)), genre_(std::move(genre)), budget_(budget), team_(std::move(team)),
          backlog_(std::make_shared<Backlog>(title_ + " backlog")), bugs_(std::make_shared<BugTracker>()),
          assets_(std::make_shared<AssetLibrary>(title_ + " assets", 1024.0 * 1024.0)),
          repo_(std::make_shared<Repository>(title_)), schedule_(0), day_(0) {
        if (title_.empty() || genre_.empty() || !team_) throw InvalidProjectDataException("Некорректный проект");
    }
    const std::string& title() const { return title_; }
    const std::string& genre() const { return genre_; }
    int day() const { return day_; }
    Budget& budget() { return budget_; }
    Team& team() { return *team_; }
    Backlog& backlog() { return *backlog_; }
    BugTracker& bugs() { return *bugs_; }
    AssetLibrary& assets() { return *assets_; }
    std::shared_ptr<Repository> repository() const { return repo_; }
    Schedule& schedule() { return schedule_; }
    void advanceDay(int days = 1) {
        if (days <= 0) throw InvalidProjectDataException("Некорректное число дней");
        day_ += days;
    }
    void payMonthlySalaries() { budget_.spend(team_->totalSalary()); }
    double readiness() const {
        int n = backlog_->size();
        int finished = backlog_->countByState(TaskState::Done);
        return n == 0 ? 0.0 : static_cast<double>(finished) / n;
    }
    bool isReadyForRelease() const { return readiness() >= 0.999 && bugs_->criticalOpen() == 0; }
};

// Описание: Игровая студия: сотрудники, проекты и касса
class Studio {
    std::string name_;
    double cash_;
    std::vector<std::shared_ptr<Employee>> staff_;
    std::vector<std::shared_ptr<GameProject>> projects_;

public:
    Studio(std::string name, double cash) : name_(std::move(name)), cash_(cash) {
        if (name_.empty() || cash_ < 0) throw InvalidProjectDataException("Некорректная студия");
    }
    const std::string& name() const { return name_; }
    double cash() const { return cash_; }
    int staffCount() const { return static_cast<int>(staff_.size()); }
    int projectCount() const { return static_cast<int>(projects_.size()); }
    void hire(std::shared_ptr<Employee> e) {
        if (!e) throw InvalidProjectDataException("Пустой сотрудник");
        for (const auto& x : staff_)
            if (x->id() == e->id()) throw InvalidProjectDataException("Сотрудник уже работает в студии");
        staff_.push_back(std::move(e));
    }
    void fire(int id) {
        auto it = std::find_if(staff_.begin(), staff_.end(), [id](const std::shared_ptr<Employee>& e) { return e->id() == id; });
        if (it == staff_.end()) throw EmployeeNotFoundException("Сотрудник не найден в студии");
        staff_.erase(it);
    }
    void startProject(std::shared_ptr<GameProject> p) {
        if (!p) throw InvalidProjectDataException("Пустой проект");
        if (p->budget().total() > cash_) throw BudgetExceededException("В кассе недостаточно средств под проект");
        cash_ -= p->budget().total();
        projects_.push_back(std::move(p));
    }
    void receiveRevenue(double amount) {
        if (amount <= 0) throw InvalidProjectDataException("Некорректная выручка");
        cash_ += amount;
    }
    double monthlyPayroll() const {
        double sum = 0;
        for (const auto& e : staff_) sum += e->monthlyCost();
        return sum;
    }
    int runwayMonths() const {
        double p = monthlyPayroll();
        return p == 0 ? 0 : static_cast<int>(cash_ / p);
    }
};

}  // namespace gamedev

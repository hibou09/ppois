#pragma once
#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include "exceptions.hpp"
#include "people.hpp"

namespace gamedev {

enum class TaskState { Todo, InProgress, Review, Done };
enum class Severity { Minor, Major, Critical };
enum class BugStatus { Open, Fixed, Closed };

// Описание: Задача разработки с оценкой в часах и жизненным циклом
class Task {
    int id_;
    std::string title_;
    double estimateHours_;
    double spentHours_;
    TaskState state_;
    std::shared_ptr<Employee> assignee_;

public:
    Task(int id, std::string title, double estimateHours)
        : id_(id), title_(std::move(title)), estimateHours_(estimateHours), spentHours_(0), state_(TaskState::Todo) {
        if (id_ < 0 || title_.empty() || estimateHours_ <= 0) throw InvalidProjectDataException("Некорректные данные задачи");
    }
    int id() const { return id_; }
    const std::string& title() const { return title_; }
    double estimateHours() const { return estimateHours_; }
    double spentHours() const { return spentHours_; }
    TaskState state() const { return state_; }
    std::shared_ptr<Employee> assignee() const { return assignee_; }
    void assignTo(std::shared_ptr<Employee> e) {
        if (!e) throw InvalidProjectDataException("Пустой исполнитель");
        if (state_ == TaskState::Done) throw InvalidTaskStateException("Задача уже завершена");
        assignee_ = std::move(e);
    }
    void start() {
        if (!assignee_) throw InvalidTaskStateException("У задачи нет исполнителя");
        if (state_ != TaskState::Todo) throw InvalidTaskStateException("Задачу нельзя начать из текущего состояния");
        state_ = TaskState::InProgress;
    }
    void logHours(double hours) {
        if (state_ != TaskState::InProgress) throw InvalidTaskStateException("Задача не в работе");
        if (hours <= 0) throw InvalidProjectDataException("Часы должны быть положительными");
        spentHours_ += hours;
    }
    void sendToReview() {
        if (state_ != TaskState::InProgress) throw InvalidTaskStateException("Задача не в работе");
        state_ = TaskState::Review;
    }
    void complete() {
        if (state_ != TaskState::Review) throw InvalidTaskStateException("Задача не прошла ревью");
        state_ = TaskState::Done;
    }
    double progress() const {
        if (state_ == TaskState::Done) return 1.0;
        return std::min(1.0, spentHours_ / estimateHours_);
    }
    double remainingHours() const { return std::max(0.0, estimateHours_ - spentHours_); }
    bool isOverrun() const { return spentHours_ > estimateHours_; }
};

// Описание: Бэклог проекта: список задач
class Backlog {
    std::string name_;
    std::vector<std::shared_ptr<Task>> tasks_;

public:
    explicit Backlog(std::string name = "Backlog") : name_(std::move(name)) {}
    const std::string& name() const { return name_; }
    int size() const { return static_cast<int>(tasks_.size()); }
    void add(std::shared_ptr<Task> t) {
        if (!t) throw InvalidProjectDataException("Пустая задача");
        for (const auto& x : tasks_)
            if (x->id() == t->id()) throw InvalidProjectDataException("Задача с таким id уже есть");
        tasks_.push_back(std::move(t));
    }
    std::shared_ptr<Task> find(int id) const {
        for (const auto& t : tasks_)
            if (t->id() == id) return t;
        throw TaskNotFoundException("Задача не найдена");
    }
    void remove(int id) {
        auto it = std::find_if(tasks_.begin(), tasks_.end(), [id](const std::shared_ptr<Task>& t) { return t->id() == id; });
        if (it == tasks_.end()) throw TaskNotFoundException("Задача не найдена");
        tasks_.erase(it);
    }
    double totalEstimate() const {
        double sum = 0;
        for (const auto& t : tasks_) sum += t->estimateHours();
        return sum;
    }
    int countByState(TaskState s) const {
        return static_cast<int>(std::count_if(tasks_.begin(), tasks_.end(),
                                              [s](const std::shared_ptr<Task>& t) { return t->state() == s; }));
    }
    int unassignedCount() const {
        return static_cast<int>(std::count_if(tasks_.begin(), tasks_.end(),
                                              [](const std::shared_ptr<Task>& t) { return t->assignee() == nullptr; }));
    }
    std::shared_ptr<Task> pickNext() const {
        std::shared_ptr<Task> best;
        for (const auto& t : tasks_)
            if (t->state() == TaskState::Todo && (!best || t->estimateHours() < best->estimateHours())) best = t;
        if (!best) throw TaskNotFoundException("Нет задач к выполнению");
        return best;
    }
};

// Описание: Спринт: ограниченный по времени набор задач
class Sprint {
    int number_;
    double capacityHours_;
    double plannedHours_;
    bool active_;
    std::vector<std::shared_ptr<Task>> tasks_;

public:
    Sprint(int number, double capacityHours)
        : number_(number), capacityHours_(capacityHours), plannedHours_(0), active_(false) {
        if (number_ <= 0 || capacityHours_ <= 0) throw InvalidProjectDataException("Некорректные данные спринта");
    }
    int number() const { return number_; }
    bool isActive() const { return active_; }
    double plannedHours() const { return plannedHours_; }
    void addTask(std::shared_ptr<Task> t) {
        if (!t) throw InvalidProjectDataException("Пустая задача");
        if (active_) throw InvalidTaskStateException("Нельзя менять активный спринт");
        if (plannedHours_ + t->estimateHours() > capacityHours_)
            throw InsufficientResourcesException("Спринт переполнен по часам");
        plannedHours_ += t->estimateHours();
        tasks_.push_back(std::move(t));
    }
    void start() {
        if (tasks_.empty()) throw InvalidTaskStateException("Нельзя начать пустой спринт");
        if (active_) throw InvalidTaskStateException("Спринт уже начат");
        active_ = true;
    }
    int finish() {
        if (!active_) throw InvalidTaskStateException("Спринт не начат");
        active_ = false;
        return completedCount();
    }
    int completedCount() const {
        return static_cast<int>(std::count_if(tasks_.begin(), tasks_.end(),
                                              [](const std::shared_ptr<Task>& t) { return t->state() == TaskState::Done; }));
    }
    double velocity() const {
        double sum = 0;
        for (const auto& t : tasks_)
            if (t->state() == TaskState::Done) sum += t->estimateHours();
        return sum;
    }
    double loadFactor() const { return plannedHours_ / capacityHours_; }
};

// Описание: Баг, найденный тестировщиком
class Bug {
    int id_;
    std::string title_;
    Severity severity_;
    BugStatus status_;
    std::shared_ptr<QATester> reporter_;

public:
    Bug(int id, std::string title, Severity severity, std::shared_ptr<QATester> reporter)
        : id_(id), title_(std::move(title)), severity_(severity), status_(BugStatus::Open), reporter_(std::move(reporter)) {
        if (id_ < 0 || title_.empty()) throw InvalidProjectDataException("Некорректные данные бага");
    }
    int id() const { return id_; }
    const std::string& title() const { return title_; }
    Severity severity() const { return severity_; }
    BugStatus status() const { return status_; }
    std::shared_ptr<QATester> reporter() const { return reporter_; }
    void fix() {
        if (status_ != BugStatus::Open) throw InvalidTaskStateException("Баг не открыт");
        status_ = BugStatus::Fixed;
    }
    void close() {
        if (status_ != BugStatus::Fixed) throw InvalidTaskStateException("Баг не исправлен");
        status_ = BugStatus::Closed;
    }
    void reopen() {
        if (status_ == BugStatus::Open) throw InvalidTaskStateException("Баг уже открыт");
        status_ = BugStatus::Open;
    }
    bool isBlocking() const { return severity_ == Severity::Critical && status_ == BugStatus::Open; }
};

// Описание: Баг-трекер проекта
class BugTracker {
    std::vector<std::shared_ptr<Bug>> bugs_;
    int nextId_;

public:
    BugTracker() : nextId_(1) {}
    int total() const { return static_cast<int>(bugs_.size()); }
    std::shared_ptr<Bug> report(const std::string& title, Severity severity, std::shared_ptr<QATester> reporter) {
        auto bug = std::make_shared<Bug>(nextId_, title, severity, reporter);
        ++nextId_;
        if (reporter) reporter->registerBug();
        bugs_.push_back(bug);
        return bug;
    }
    std::shared_ptr<Bug> find(int id) const {
        for (const auto& b : bugs_)
            if (b->id() == id) return b;
        throw BugNotFoundException("Баг не найден");
    }
    void resolve(int id) {
        auto b = find(id);
        b->fix();
        b->close();
    }
    int openCount() const {
        return static_cast<int>(std::count_if(bugs_.begin(), bugs_.end(),
                                              [](const std::shared_ptr<Bug>& b) { return b->status() == BugStatus::Open; }));
    }
    int criticalOpen() const {
        return static_cast<int>(std::count_if(bugs_.begin(), bugs_.end(),
                                              [](const std::shared_ptr<Bug>& b) { return b->isBlocking(); }));
    }
    int countBySeverity(Severity s) const {
        return static_cast<int>(std::count_if(bugs_.begin(), bugs_.end(),
                                              [s](const std::shared_ptr<Bug>& b) { return b->severity() == s; }));
    }
};

// Описание: Бюджет проекта
class Budget {
    double total_;
    double spent_;

public:
    explicit Budget(double total) : total_(total), spent_(0) {
        if (total_ < 0) throw InvalidProjectDataException("Бюджет не может быть отрицательным");
    }
    double total() const { return total_; }
    double spent() const { return spent_; }
    double remaining() const { return total_ - spent_; }
    void spend(double amount) {
        if (amount <= 0) throw InvalidProjectDataException("Сумма должна быть положительной");
        if (amount > remaining()) throw BudgetExceededException("Недостаточно бюджета");
        spent_ += amount;
    }
    void refund(double amount) {
        if (amount <= 0 || amount > spent_) throw InvalidProjectDataException("Некорректная сумма возврата");
        spent_ -= amount;
    }
    void increase(double amount) {
        if (amount <= 0) throw InvalidProjectDataException("Сумма должна быть положительной");
        total_ += amount;
    }
    double utilization() const { return total_ == 0 ? 0.0 : spent_ / total_; }
    bool isAtRisk(double threshold) const { return utilization() >= threshold; }
};

// Описание: Веха проекта с дедлайном
class Milestone {
    std::string name_;
    int deadlineDay_;
    bool reached_;
    double reward_;

public:
    Milestone(std::string name, int deadlineDay, double reward = 0)
        : name_(std::move(name)), deadlineDay_(deadlineDay), reached_(false), reward_(reward) {
        if (name_.empty() || deadlineDay_ < 0 || reward_ < 0) throw InvalidProjectDataException("Некорректная веха");
    }
    const std::string& name() const { return name_; }
    int deadlineDay() const { return deadlineDay_; }
    bool isReached() const { return reached_; }
    double reward() const { return reward_; }
    bool reach(int today) {
        if (reached_) throw InvalidTaskStateException("Веха уже достигнута");
        reached_ = true;
        return today <= deadlineDay_;
    }
    int daysLeft(int today) const { return deadlineDay_ - today; }
    bool isOverdue(int today) const { return !reached_ && today > deadlineDay_; }
};

// Описание: Календарный план проекта: набор вех
class Schedule {
    int startDay_;
    std::vector<Milestone> milestones_;

public:
    explicit Schedule(int startDay = 0) : startDay_(startDay) {
        if (startDay_ < 0) throw InvalidProjectDataException("Некорректный день старта");
    }
    int startDay() const { return startDay_; }
    int size() const { return static_cast<int>(milestones_.size()); }
    void add(const Milestone& m) {
        for (const auto& x : milestones_)
            if (x.name() == m.name()) throw InvalidProjectDataException("Веха уже существует");
        if (m.deadlineDay() < startDay_) throw InvalidProjectDataException("Дедлайн раньше старта");
        milestones_.push_back(m);
    }
    Milestone& find(const std::string& name) {
        for (auto& m : milestones_)
            if (m.name() == name) return m;
        throw InvalidProjectDataException("Веха не найдена");
    }
    bool reach(const std::string& name, int today) { return find(name).reach(today); }
    const Milestone& nextMilestone(int today) const {
        const Milestone* best = nullptr;
        for (const auto& m : milestones_)
            if (!m.isReached() && m.deadlineDay() >= today && (!best || m.deadlineDay() < best->deadlineDay())) best = &m;
        if (!best) throw InvalidProjectDataException("Нет предстоящих вех");
        return *best;
    }
    int overdueCount(int today) const {
        return static_cast<int>(std::count_if(milestones_.begin(), milestones_.end(),
                                              [today](const Milestone& m) { return m.isOverdue(today); }));
    }
    double completionRate() const {
        if (milestones_.empty()) return 0.0;
        int done = static_cast<int>(std::count_if(milestones_.begin(), milestones_.end(),
                                                  [](const Milestone& m) { return m.isReached(); }));
        return static_cast<double>(done) / milestones_.size();
    }
};

}  // namespace gamedev

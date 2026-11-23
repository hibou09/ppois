#pragma once
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include "exceptions.hpp"

namespace gamedev {

enum class Role { Programmer, Designer, Artist, SoundEngineer, Tester, Producer };

// Описание: Базовый (абстрактный) сотрудник игровой студии
class Employee {
protected:
    int id_;
    std::string name_;
    double salary_;
    int skill_;
    int hoursWorked_;

public:
    Employee(int id, std::string name, double salary, int skill)
        : id_(id), name_(std::move(name)), salary_(salary), skill_(skill), hoursWorked_(0) {
        if (id_ < 0 || name_.empty() || salary_ < 0 || skill_ < 1 || skill_ > 10)
            throw InvalidProjectDataException("Некорректные данные сотрудника");
    }
    virtual ~Employee() = default;
    int id() const { return id_; }
    const std::string& name() const { return name_; }
    double salary() const { return salary_; }
    int skill() const { return skill_; }
    int hoursWorked() const { return hoursWorked_; }
    virtual Role role() const = 0;
    void work(int hours) {
        if (hours <= 0 || hours > 24) throw InvalidProjectDataException("Недопустимое число рабочих часов");
        hoursWorked_ += hours;
    }
    void raiseSalary(double percent) {
        if (percent <= 0 || percent > 100) throw InvalidProjectDataException("Недопустимый процент повышения");
        salary_ += salary_ * percent / 100.0;
    }
    void train() {
        if (skill_ < 10) ++skill_;
    }
    double monthlyCost() const { return salary_ * 1.3; }
    double productivity() const { return skill_ * 1.0 + hoursWorked_ / 1000.0; }
};

// Описание: Программист: пишет код и исправляет баги
class Programmer : public Employee {
    std::string language_;
    int linesWritten_;
    int bugsFixed_;

public:
    Programmer(int id, std::string name, double salary, int skill, std::string language)
        : Employee(id, std::move(name), salary, skill), language_(std::move(language)),
          linesWritten_(0), bugsFixed_(0) {}
    Role role() const override { return Role::Programmer; }
    int writeCode(int hours) {
        work(hours);
        int lines = hours * 8 * skill_;
        linesWritten_ += lines;
        return lines;
    }
    void fixBugs(int count) {
        if (count < 0) throw InvalidProjectDataException("Отрицательное число багов");
        bugsFixed_ += count;
    }
    bool canReview(const Programmer& author) const { return skill_ >= author.skill_; }
    const std::string& language() const { return language_; }
    int linesWritten() const { return linesWritten_; }
    int bugsFixed() const { return bugsFixed_; }
};

// Описание: Гейм-дизайнер: придумывает механики и балансирует сложность
class Designer : public Employee {
    std::string specialization_;
    int documentsWritten_;
    int mechanicsInvented_;

public:
    Designer(int id, std::string name, double salary, int skill, std::string specialization)
        : Employee(id, std::move(name), salary, skill), specialization_(std::move(specialization)),
          documentsWritten_(0), mechanicsInvented_(0) {}
    Role role() const override { return Role::Designer; }
    void writeDesignDoc(int hours) {
        work(hours);
        ++documentsWritten_;
    }
    int inventMechanics(int hours) {
        work(hours);
        int n = std::max(1, hours * skill_ / 8);
        mechanicsInvented_ += n;
        return n;
    }
    bool balanceDifficulty(int current, int target) const { return std::abs(current - target) <= skill_; }
    const std::string& specialization() const { return specialization_; }
    int documentsWritten() const { return documentsWritten_; }
    int mechanicsInvented() const { return mechanicsInvented_; }
};

// Описание: Художник: создаёт графические ассеты
class Artist : public Employee {
    std::string style_;
    int assetsCreated_;

public:
    Artist(int id, std::string name, double salary, int skill, std::string style)
        : Employee(id, std::move(name), salary, skill), style_(std::move(style)), assetsCreated_(0) {}
    Role role() const override { return Role::Artist; }
    int drawAssets(int hours) {
        work(hours);
        int n = std::max(1, hours * skill_ / 4);
        assetsCreated_ += n;
        return n;
    }
    void changeStyle(const std::string& newStyle) {
        if (newStyle.empty()) throw InvalidProjectDataException("Пустой стиль");
        style_ = newStyle;
    }
    const std::string& style() const { return style_; }
    int assetsCreated() const { return assetsCreated_; }
};

// Описание: Звукорежиссёр: пишет музыку и звуковые эффекты
class SoundEngineer : public Employee {
    std::string genre_;
    int tracksComposed_;

public:
    SoundEngineer(int id, std::string name, double salary, int skill, std::string genre)
        : Employee(id, std::move(name), salary, skill), genre_(std::move(genre)), tracksComposed_(0) {}
    Role role() const override { return Role::SoundEngineer; }
    int compose(int minutes) {
        if (minutes <= 0) throw InvalidProjectDataException("Длительность трека должна быть положительной");
        ++tracksComposed_;
        return minutes * skill_;
    }
    double mixQuality() const { return skill_ * 10.0; }
    const std::string& genre() const { return genre_; }
    int tracksComposed() const { return tracksComposed_; }
};

// Описание: Тестировщик: прогоняет тест-кейсы и находит баги
class QATester : public Employee {
    int testsRun_;
    int bugsFound_;

public:
    QATester(int id, std::string name, double salary, int skill)
        : Employee(id, std::move(name), salary, skill), testsRun_(0), bugsFound_(0) {}
    Role role() const override { return Role::Tester; }
    int runTests(int cases) {
        if (cases <= 0) throw InvalidProjectDataException("Число тест-кейсов должно быть положительным");
        testsRun_ += cases;
        int found = cases * skill_ / 20;
        bugsFound_ += found;
        return found;
    }
    void registerBug() { ++bugsFound_; }
    double efficiency() const { return testsRun_ == 0 ? 0.0 : static_cast<double>(bugsFound_) / testsRun_; }
    int testsRun() const { return testsRun_; }
    int bugsFound() const { return bugsFound_; }
};

// Описание: Команда студии: группа сотрудников ограниченного размера
class Team {
    std::string name_;
    int capacity_;
    std::vector<std::shared_ptr<Employee>> members_;

public:
    Team(std::string name, int capacity) : name_(std::move(name)), capacity_(capacity) {
        if (name_.empty() || capacity_ <= 0) throw InvalidProjectDataException("Некорректные данные команды");
    }
    const std::string& name() const { return name_; }
    int capacity() const { return capacity_; }
    int size() const { return static_cast<int>(members_.size()); }
    bool isFull() const { return size() >= capacity_; }
    bool hasMember(int id) const {
        return std::any_of(members_.begin(), members_.end(),
                           [id](const std::shared_ptr<Employee>& e) { return e->id() == id; });
    }
    void addMember(std::shared_ptr<Employee> e) {
        if (!e) throw InvalidProjectDataException("Пустой сотрудник");
        if (isFull()) throw TeamCapacityException("Команда " + name_ + " переполнена");
        if (hasMember(e->id())) throw TeamCapacityException("Сотрудник уже в команде " + name_);
        members_.push_back(std::move(e));
    }
    void removeMember(int id) {
        auto it = std::find_if(members_.begin(), members_.end(),
                               [id](const std::shared_ptr<Employee>& e) { return e->id() == id; });
        if (it == members_.end()) throw EmployeeNotFoundException("Сотрудник не найден в команде");
        members_.erase(it);
    }
    std::shared_ptr<Employee> findMember(int id) const {
        for (const auto& e : members_)
            if (e->id() == id) return e;
        throw EmployeeNotFoundException("Сотрудник не найден в команде");
    }
    double totalSalary() const {
        double sum = 0;
        for (const auto& e : members_) sum += e->salary();
        return sum;
    }
    double averageSkill() const {
        if (members_.empty()) return 0.0;
        double sum = 0;
        for (const auto& e : members_) sum += e->skill();
        return sum / members_.size();
    }
    int countByRole(Role r) const {
        return static_cast<int>(std::count_if(members_.begin(), members_.end(),
                                              [r](const std::shared_ptr<Employee>& e) { return e->role() == r; }));
    }
};

// Описание: Продюсер: руководит командой и утверждает расходы
class Producer : public Employee {
    double expenseLimit_;
    std::shared_ptr<Team> team_;
    int decisionsMade_;

public:
    Producer(int id, std::string name, double salary, int skill, double expenseLimit)
        : Employee(id, std::move(name), salary, skill), expenseLimit_(expenseLimit), decisionsMade_(0) {}
    Role role() const override { return Role::Producer; }
    void assignTeam(std::shared_ptr<Team> team) {
        if (!team) throw InvalidProjectDataException("Пустая команда");
        team_ = std::move(team);
    }
    bool approveExpense(double amount) {
        ++decisionsMade_;
        return amount > 0 && amount <= expenseLimit_;
    }
    double evaluateTeam() const {
        if (!team_) throw InvalidProjectDataException("Продюсеру не назначена команда");
        return team_->averageSkill();
    }
    double expenseLimit() const { return expenseLimit_; }
    int decisionsMade() const { return decisionsMade_; }
};

}  // namespace gamedev

#pragma once

// Пользовательский класс для демонстрации сортировок и графа.

#include <ostream>
#include <string>
#include <utility>

namespace lab4 {

class Student {
public:
    Student() = default;
    Student(std::string name, int age, int grade)
        : name_(std::move(name)), age_(age), grade_(grade) {}

    const std::string& name() const noexcept { return name_; }
    int age() const noexcept { return age_; }
    int grade() const noexcept { return grade_; }

    // Естественный порядок: по оценке, затем по имени, затем по возрасту.
    friend bool operator<(const Student& a, const Student& b) {
        if (a.grade_ != b.grade_) return a.grade_ < b.grade_;
        if (a.name_ != b.name_) return a.name_ < b.name_;
        return a.age_ < b.age_;
    }
    friend bool operator==(const Student& a, const Student& b) {
        return a.name_ == b.name_ && a.age_ == b.age_ && a.grade_ == b.grade_;
    }
    friend bool operator!=(const Student& a, const Student& b) { return !(a == b); }

    friend std::ostream& operator<<(std::ostream& os, const Student& s) {
        return os << s.name_ << " (возраст " << s.age_ << ", оценка " << s.grade_ << ")";
    }

private:
    std::string name_;
    int age_ = 0;
    int grade_ = 0;
};

}  // namespace lab4

#pragma once
// Минимальный фреймворк юнит-тестов (без внешних зависимостей).
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace minitest {

struct TestCase {
    std::string name;
    std::function<void()> body;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> r;
    return r;
}

struct Registrar {
    Registrar(const std::string& name, std::function<void()> body) { registry().push_back({name, std::move(body)}); }
};

struct AssertionFailed {
    std::string message;
};

inline int runAll() {
    int passed = 0, failed = 0;
    for (const auto& t : registry()) {
        try {
            t.body();
            ++passed;
        } catch (const AssertionFailed& f) {
            ++failed;
            std::cout << "[FAIL] " << t.name << ": " << f.message << "\n";
        } catch (const std::exception& e) {
            ++failed;
            std::cout << "[FAIL] " << t.name << ": неожиданное исключение: " << e.what() << "\n";
        }
    }
    std::cout << "\nИтого: " << passed << " пройдено, " << failed << " провалено, всего " << registry().size() << "\n";
    return failed == 0 ? 0 : 1;
}

}  // namespace minitest

#define TEST(name)                                                       \
    static void name();                                                  \
    static minitest::Registrar registrar_##name(#name, name);            \
    static void name()

#define CHECK(cond)                                                                                 \
    do {                                                                                            \
        if (!(cond))                                                                                \
            throw minitest::AssertionFailed{std::string(__FILE__) + ":" + std::to_string(__LINE__) + \
                                            " условие не выполнено: " #cond};                       \
    } while (0)

#define CHECK_NEAR(a, b, eps) CHECK(std::fabs((a) - (b)) <= (eps))

#define CHECK_THROWS(expr, ExType)                                                                    \
    do {                                                                                              \
        bool thrown_ = false;                                                                         \
        try {                                                                                         \
            expr;                                                                                     \
        } catch (const ExType&) {                                                                     \
            thrown_ = true;                                                                           \
        }                                                                                             \
        if (!thrown_)                                                                                 \
            throw minitest::AssertionFailed{std::string(__FILE__) + ":" + std::to_string(__LINE__) +   \
                                            " ожидалось исключение " #ExType};                        \
    } while (0)

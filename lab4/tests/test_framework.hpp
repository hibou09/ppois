#pragma once

// Минимальный фреймворк для unit-тестов (без внешних зависимостей).

#include <exception>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace testfw {

struct TestCase {
    std::string name;
    std::function<void()> body;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int& failures() {
    static int count = 0;
    return count;
}

inline int& checks() {
    static int count = 0;
    return count;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> body) { registry().push_back({name, std::move(body)}); }
};

inline void report_failure(const char* file, int line, const std::string& message) {
    ++failures();
    std::cerr << "    FAIL " << file << ':' << line << ": " << message << '\n';
}

inline int run_all() {
    int failed_tests = 0;
    for (const auto& test : registry()) {
        const int before = failures();
        try {
            test.body();
        } catch (const std::exception& e) {
            report_failure(__FILE__, __LINE__, std::string("неожиданное исключение: ") + e.what());
        } catch (...) {
            report_failure(__FILE__, __LINE__, "неожиданное исключение неизвестного типа");
        }
        const bool ok = failures() == before;
        if (!ok) ++failed_tests;
        std::cout << (ok ? "[ OK ] " : "[FAIL] ") << test.name << '\n';
    }
    std::cout << "\nТестов: " << registry().size() << ", проверок: " << checks() << ", провалено тестов: " << failed_tests
              << '\n';
    return failed_tests == 0 ? 0 : 1;
}

}  // namespace testfw

#define TEST(name)                                                    \
    static void test_##name();                                        \
    static ::testfw::Registrar registrar_##name(#name, test_##name);  \
    static void test_##name()

#define CHECK(cond)                                                        \
    do {                                                                   \
        ++::testfw::checks();                                              \
        if (!(cond)) ::testfw::report_failure(__FILE__, __LINE__, #cond);  \
    } while (0)

#define CHECK_EQ(a, b)                                                                              \
    do {                                                                                            \
        ++::testfw::checks();                                                                       \
        if (!((a) == (b))) {                                                                        \
            std::ostringstream oss_;                                                                \
            oss_ << #a " == " #b;                                                                   \
            ::testfw::report_failure(__FILE__, __LINE__, oss_.str());                               \
        }                                                                                           \
    } while (0)

#define CHECK_THROWS(expr, ExType)                                                                  \
    do {                                                                                            \
        ++::testfw::checks();                                                                       \
        bool thrown_ = false;                                                                       \
        try {                                                                                       \
            (void)(expr);                                                                           \
        } catch (const ExType&) {                                                                   \
            thrown_ = true;                                                                         \
        } catch (...) {                                                                             \
        }                                                                                           \
        if (!thrown_) ::testfw::report_failure(__FILE__, __LINE__, #expr " должно бросить " #ExType); \
    } while (0)

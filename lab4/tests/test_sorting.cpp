#include <algorithm>
#include <array>
#include <climits>
#include <cstdint>
#include <functional>
#include <list>
#include <random>
#include <string>
#include <vector>

#include "lab4/sorting.hpp"
#include "lab4/student.hpp"
#include "test_framework.hpp"

using lab4::Student;

TEST(insertion_sort_empty_and_single) {
    std::vector<int> empty;
    lab4::insertion_sort(empty);
    CHECK(empty.empty());
    std::vector<int> one{42};
    lab4::insertion_sort(one);
    CHECK_EQ(one[0], 42);
}

TEST(insertion_sort_vector_basic) {
    std::vector<int> v{5, 2, 9, -1, 3, 3, 0};
    lab4::insertion_sort(v);
    CHECK((v == std::vector<int>{-1, 0, 2, 3, 3, 5, 9}));
}

TEST(insertion_sort_already_sorted_and_reversed) {
    std::vector<int> sorted{1, 2, 3, 4, 5};
    lab4::insertion_sort(sorted);
    CHECK((sorted == std::vector<int>{1, 2, 3, 4, 5}));
    std::vector<int> reversed{5, 4, 3, 2, 1};
    lab4::insertion_sort(reversed);
    CHECK((reversed == std::vector<int>{1, 2, 3, 4, 5}));
}

TEST(insertion_sort_c_array) {
    int arr[] = {7, 3, 5, 1, 9, 2};
    lab4::insertion_sort(arr);
    CHECK(std::is_sorted(std::begin(arr), std::end(arr)));
}

TEST(insertion_sort_std_array_and_list) {
    std::array<double, 4> a{{2.5, -1.0, 3.25, 0.0}};
    lab4::insertion_sort(a);
    CHECK(std::is_sorted(a.begin(), a.end()));
    std::list<std::string> l{"pear", "apple", "fig", "banana"};
    lab4::insertion_sort(l);
    CHECK_EQ(l.front(), std::string("apple"));
    CHECK_EQ(l.back(), std::string("pear"));
}

TEST(insertion_sort_iterator_range_and_pointers) {
    std::vector<int> v{9, 8, 7, 6, 5, 4};
    lab4::insertion_sort(v.begin() + 1, v.end() - 1);  // сортируем только середину
    CHECK((v == std::vector<int>{9, 5, 6, 7, 8, 4}));
    int arr[] = {3, 1, 2};
    lab4::insertion_sort(arr, arr + 3);
    CHECK((std::vector<int>(arr, arr + 3) == std::vector<int>{1, 2, 3}));
}

TEST(insertion_sort_custom_comparator) {
    std::vector<int> v{3, 1, 4, 1, 5, 9, 2, 6};
    lab4::insertion_sort(v, std::greater<>());
    CHECK(std::is_sorted(v.begin(), v.end(), std::greater<>()));
    lab4::insertion_sort(v.begin(), v.end(), [](int a, int b) { return a < b; });
    CHECK(std::is_sorted(v.begin(), v.end()));
}

TEST(insertion_sort_strings) {
    std::vector<std::string> v{"delta", "alpha", "charlie", "bravo"};
    lab4::insertion_sort(v);
    CHECK_EQ(v[0], std::string("alpha"));
    CHECK_EQ(v[3], std::string("delta"));
}

TEST(insertion_sort_students_default_and_comparator) {
    std::vector<Student> v{{"Б", 20, 5}, {"А", 19, 5}, {"В", 21, 3}};
    lab4::insertion_sort(v);
    CHECK_EQ(v[0].name(), std::string("В"));  // оценка 3
    CHECK_EQ(v[1].name(), std::string("А"));  // оценка 5, имя А < Б
    lab4::insertion_sort(v, [](const Student& a, const Student& b) { return a.age() > b.age(); });
    CHECK_EQ(v[0].age(), 21);
    CHECK_EQ(v[2].age(), 19);
}

TEST(insertion_sort_is_stable) {
    std::vector<Student> v{{"a", 1, 5}, {"b", 1, 3}, {"c", 1, 5}, {"d", 1, 3}};
    lab4::insertion_sort(v, [](const Student& x, const Student& y) { return x.grade() < y.grade(); });
    CHECK_EQ(v[0].name(), std::string("b"));
    CHECK_EQ(v[1].name(), std::string("d"));
    CHECK_EQ(v[2].name(), std::string("a"));
    CHECK_EQ(v[3].name(), std::string("c"));
}

TEST(insertion_sort_random_matches_std_sort) {
    std::mt19937 rng(1);
    for (int round = 0; round < 50; ++round) {
        std::vector<int> v(static_cast<std::size_t>(rng() % 60));
        for (int& x : v) x = static_cast<int>(rng() % 41) - 20;
        std::vector<int> expected = v;
        std::sort(expected.begin(), expected.end());
        lab4::insertion_sort(v);
        CHECK(v == expected);
    }
}

// ---------------------------------------------------------------------------

TEST(counting_sort_empty_and_single) {
    std::vector<int> empty;
    lab4::counting_sort(empty);
    CHECK(empty.empty());
    std::vector<int> one{7};
    lab4::counting_sort(one);
    CHECK_EQ(one[0], 7);
}

TEST(counting_sort_vector_with_negatives) {
    std::vector<int> v{4, -3, 0, 4, -3, 10, 1, -8};
    lab4::counting_sort(v);
    CHECK((v == std::vector<int>{-8, -3, -3, 0, 1, 4, 4, 10}));
}

TEST(counting_sort_all_equal) {
    std::vector<int> v(10, 5);
    lab4::counting_sort(v);
    CHECK((v == std::vector<int>(10, 5)));
}

TEST(counting_sort_c_array_list_and_iterators) {
    int arr[] = {3, 1, 2, 3, 1};
    lab4::counting_sort(arr);
    CHECK(std::is_sorted(std::begin(arr), std::end(arr)));
    std::list<int> l{9, 3, 7, 3};
    lab4::counting_sort(l);
    CHECK((std::vector<int>(l.begin(), l.end()) == std::vector<int>{3, 3, 7, 9}));
    std::vector<int> v{5, 4, 3, 2, 1};
    lab4::counting_sort(v.begin(), v.begin() + 3);
    CHECK((v == std::vector<int>{3, 4, 5, 2, 1}));
}

TEST(counting_sort_various_integral_types) {
    std::vector<signed char> c{127, -128, 0, 5};
    lab4::counting_sort(c);
    CHECK(std::is_sorted(c.begin(), c.end()));
    std::vector<unsigned char> uc{255, 0, 100};
    lab4::counting_sort(uc);
    CHECK(std::is_sorted(uc.begin(), uc.end()));
    std::vector<short> s{300, -300, 0};
    lab4::counting_sort(s);
    CHECK(std::is_sorted(s.begin(), s.end()));
    std::vector<long long> ll{5000000000LL, 5000000003LL, 5000000001LL};
    lab4::counting_sort(ll);
    CHECK(std::is_sorted(ll.begin(), ll.end()));
}

TEST(counting_sort_by_key_and_stability) {
    std::vector<Student> v{{"a", 20, 5}, {"b", 18, 7}, {"c", 20, 3}, {"d", 18, 9}, {"e", 19, 1}};
    lab4::counting_sort(v, [](const Student& s) { return s.age(); });
    CHECK_EQ(v[0].name(), std::string("b"));
    CHECK_EQ(v[1].name(), std::string("d"));
    CHECK_EQ(v[2].name(), std::string("e"));
    CHECK_EQ(v[3].name(), std::string("a"));
    CHECK_EQ(v[4].name(), std::string("c"));
}

TEST(counting_sort_by_key_iterator_overload) {
    std::vector<Student> v{{"x", 1, 3}, {"y", 1, 1}, {"z", 1, 2}};
    lab4::counting_sort(v.begin(), v.end(), [](const Student& s) { return s.grade(); });
    CHECK_EQ(v[0].name(), std::string("y"));
    CHECK_EQ(v[2].name(), std::string("x"));
}

TEST(counting_sort_large_range_throws_and_keeps_data) {
    std::vector<int> v{0, 1000000000, 5};
    const std::vector<int> original = v;
    CHECK_THROWS(lab4::counting_sort(v), std::length_error);
    CHECK(v == original);
    std::vector<int> extreme{INT_MIN, INT_MAX};
    CHECK_THROWS(lab4::counting_sort(extreme), std::length_error);
}

TEST(counting_sort_key_exception_keeps_data) {
    std::vector<int> v{3, 2, 1};
    const std::vector<int> original = v;
    int calls = 0;
    auto bad_key = [&calls](int x) -> int {
        if (++calls == 2) throw std::runtime_error("boom");
        return x;
    };
    CHECK_THROWS(lab4::counting_sort(v, bad_key), std::runtime_error);
    CHECK(v == original);
}

TEST(counting_sort_random_matches_std_sort) {
    std::mt19937 rng(2);
    for (int round = 0; round < 50; ++round) {
        std::vector<int> v(static_cast<std::size_t>(rng() % 200));
        for (int& x : v) x = static_cast<int>(rng() % 101) - 50;
        std::vector<int> expected = v;
        std::sort(expected.begin(), expected.end());
        lab4::counting_sort(v);
        CHECK(v == expected);
    }
}

TEST(identity_key_returns_value) {
    CHECK_EQ(lab4::identity_key{}(5), 5);
    CHECK_EQ(lab4::identity_key{}('x'), 'x');
}

TEST(student_class_basics) {
    Student a("Анна", 20, 8), b("Анна", 20, 8), c("Борис", 19, 8), d("Ева", 22, 4);
    CHECK(a == b);
    CHECK(a != c);
    CHECK(!(c < a));  // одинаковая оценка, "Анна" < "Борис"
    CHECK(a < c);
    CHECK(d < a);
    CHECK(Student("А", 18, 5) < Student("А", 19, 5));  // отличается только возраст
    CHECK_EQ(Student().age(), 0);
    CHECK_EQ(a.grade(), 8);
    std::ostringstream os;
    os << a;
    CHECK(os.str().find("Анна") != std::string::npos);
}

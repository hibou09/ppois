#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace lab4 {

namespace detail {

// is_range<C>::value == true, если для C& определены std::begin/std::end
// (C-массивы и контейнеры). Для итераторов и указателей - false.
template <class C, class = void>
struct is_range : std::false_type {};

template <class C>
struct is_range<C, std::void_t<decltype(std::begin(std::declval<C&>())),
                               decltype(std::end(std::declval<C&>()))>>
    : std::true_type {};

}  // namespace detail


// Сортировка вставками

template <class BidirIt, class Compare = std::less<>>
void insertion_sort(BidirIt first, BidirIt last, Compare comp = Compare()) {
    if (first == last) {
        return;
    }
    for (BidirIt current = std::next(first); current != last; ++current) {
        typename std::iterator_traits<BidirIt>::value_type value(std::move(*current));
        BidirIt hole = current;
        while (hole != first) {
            BidirIt previous = std::prev(hole);
            if (!comp(value, *previous)) {
                break;
            }
            *hole = std::move(*previous);
            hole = previous;
        }
        *hole = std::move(value);
    }
}

// Перегрузка для контейнеров и C-массивов.
template <class Container, class Compare = std::less<>,
          std::enable_if_t<detail::is_range<Container>::value, int> = 0>
void insertion_sort(Container& container, Compare comp = Compare()) {
    insertion_sort(std::begin(container), std::end(container), comp);
}


// Сортировка подсчётом


// Ключ по умолчанию: сам элемент (для целочисленных типов).
struct identity_key {
    template <class T>
    constexpr T operator()(const T& value) const noexcept {
        return value;
    }
};

// Максимально допустимый размер диапазона ключей (max - min + 1).
// Защищает от попытки выделить гигантский массив счётчиков.
inline constexpr std::size_t kCountingSortMaxRange = 10'000'000;

// key(element) должен возвращать значение целочисленного типа (не bool).
// Сортировка по возрастанию ключа, устойчивая.
// Сложность: O(n + k), k = max_key - min_key + 1; память O(n + k).
// Исключения:
//   std::length_error - диапазон ключей больше kCountingSortMaxRange.
// При исключении из key или из-за слишком большого диапазона
// сортируемая последовательность не изменяется.
template <class FwdIt, class KeyFn = identity_key>
void counting_sort(FwdIt first, FwdIt last, KeyFn key = KeyFn()) {
    using value_type = typename std::iterator_traits<FwdIt>::value_type;
    using key_type = std::decay_t<decltype(key(*first))>;
    static_assert(std::is_integral_v<key_type> && !std::is_same_v<key_type, bool>,
                  "counting_sort: ключ должен быть целочисленного типа");
    using unsigned_key = std::make_unsigned_t<key_type>;

    // 1. Считаем ключи (последовательность пока не трогаем).
    std::vector<key_type> keys;
    for (FwdIt it = first; it != last; ++it) {
        keys.push_back(key(*it));
    }
    const std::size_t n = keys.size();
    if (n < 2) {
        return;
    }

    // 2. Диапазон ключей. Разность считаем в беззнаковом типе - без переполнения.
    const auto [min_it, max_it] = std::minmax_element(keys.begin(), keys.end());
    const key_type min_key = *min_it;
    const unsigned_key span =
        static_cast<unsigned_key>(static_cast<unsigned_key>(*max_it) - static_cast<unsigned_key>(min_key));
    if (static_cast<unsigned long long>(span) >= kCountingSortMaxRange) {
        throw std::length_error("counting_sort: слишком большой диапазон ключей");
    }
    const std::size_t buckets = static_cast<std::size_t>(span) + 1;

    auto bucket_of = [min_key](key_type k) {
        return static_cast<std::size_t>(static_cast<unsigned_key>(static_cast<unsigned_key>(k) -
                                                                  static_cast<unsigned_key>(min_key)));
    };

    // 3. Подсчёт и префиксные суммы: start[b] - позиция первого элемента корзины b.
    std::vector<std::size_t> start(buckets + 1, 0);
    for (const key_type k : keys) {
        ++start[bucket_of(k) + 1];
    }
    for (std::size_t b = 1; b <= buckets; ++b) {
        start[b] += start[b - 1];
    }

    // 4. order[dest] = индекс исходного элемента, который встанет на позицию dest.
    //    Проход слева направо сохраняет устойчивость.
    std::vector<std::size_t> order(n);
    for (std::size_t i = 0; i < n; ++i) {
        order[start[bucket_of(keys[i])]++] = i;
    }

    // 5. Перекладываем элементы в новом порядке (value_type не обязан иметь
    //    конструктор по умолчанию).
    std::vector<value_type> buffer(std::make_move_iterator(first), std::make_move_iterator(last));
    for (std::size_t dest = 0; dest < n; ++dest, ++first) {
        *first = std::move(buffer[order[dest]]);
    }
}

// Перегрузка для контейнеров и C-массивов.
template <class Container, class KeyFn = identity_key,
          std::enable_if_t<detail::is_range<Container>::value, int> = 0>
void counting_sort(Container& container, KeyFn key = KeyFn()) {
    counting_sort(std::begin(container), std::end(container), key);
}

}  // namespace lab4

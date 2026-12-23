#include "lab4/cli.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "lab4/directed_graph.hpp"
#include "lab4/sorting.hpp"
#include "lab4/student.hpp"

namespace lab4::cli {

namespace {

using Graph = DirectedGraph<std::string>;

// ---------------------------------------------------------------------------
// Ввод
// ---------------------------------------------------------------------------

// Читает целое из [lo, hi]; при неверном вводе повторяет запрос.
// Возвращает false при конце ввода.
bool read_int(std::istream& in, std::ostream& out, const std::string& prompt, long long lo, long long hi,
              long long& result) {
    std::string line;
    while (true) {
        out << prompt << std::flush;
        if (!std::getline(in, line)) return false;
        std::istringstream ss(line);
        long long value;
        char extra;
        if ((ss >> value) && !(ss >> extra) && value >= lo && value <= hi) {
            result = value;
            return true;
        }
        out << "Некорректный ввод, нужно целое число от " << lo << " до " << hi << ".\n";
    }
}

bool read_line(std::istream& in, std::ostream& out, const std::string& prompt, std::string& result) {
    out << prompt << std::flush;
    return static_cast<bool>(std::getline(in, result));
}

// Читает последовательность целых чисел из одной строки.
bool read_numbers(std::istream& in, std::ostream& out, std::vector<int>& numbers) {
    std::string line;
    while (true) {
        out << "Введите целые числа через пробел: " << std::flush;
        if (!std::getline(in, line)) return false;
        std::istringstream ss(line);
        numbers.clear();
        long long v;
        while (ss >> v) numbers.push_back(static_cast<int>(v));
        if (ss.eof() && !numbers.empty()) return true;
        out << "Некорректный ввод.\n";
    }
}

template <class Range>
void print_range(std::ostream& out, const std::string& title, const Range& range) {
    out << title;
    std::for_each(std::begin(range), std::end(range), [&](const auto& x) { out << ' ' << x; });
    out << '\n';
}

// ---------------------------------------------------------------------------
// Сортировки
// ---------------------------------------------------------------------------

std::vector<lab4::Student> sample_students() {
    return {{"Иванов", 19, 7}, {"Петров", 21, 9}, {"Сидоров", 18, 7}, {"Кузнецов", 20, 5},
            {"Смирнов", 19, 9}, {"Попов", 22, 3},  {"Волков", 18, 10}, {"Орлов", 20, 5}};
}

void print_students(std::ostream& out, const std::string& title, const std::vector<lab4::Student>& v) {
    out << title << '\n';
    std::for_each(v.begin(), v.end(), [&](const lab4::Student& s) { out << "  " << s << '\n'; });
}

void sort_int_vector(std::istream& in, std::ostream& out, bool counting) {
    std::vector<int> v;
    if (!read_numbers(in, out, v)) return;
    print_range(out, "До:   ", v);
    try {
        if (counting) {
            lab4::counting_sort(v);
        } else {
            lab4::insertion_sort(v);
        }
        print_range(out, "После:", v);
    } catch (const std::exception& e) {
        out << "Ошибка: " << e.what() << '\n';
    }
}

void sort_c_array(std::ostream& out, bool counting) {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(-20, 20);
    int array[10];
    std::generate(std::begin(array), std::end(array), [&] { return dist(rng); });
    print_range(out, "До:   ", array);
    if (counting) {
        lab4::counting_sort(array);
    } else {
        lab4::insertion_sort(array);
    }
    print_range(out, "После:", array);
}

void sort_students(std::istream& in, std::ostream& out, bool counting) {
    auto students = sample_students();
    print_students(out, "До:", students);
    long long choice;
    if (counting) {
        if (!read_int(in, out, "Ключ: 1 - возраст, 2 - оценка: ", 1, 2, choice)) return;
        if (choice == 1) {
            lab4::counting_sort(students, [](const lab4::Student& s) { return s.age(); });
        } else {
            lab4::counting_sort(students, [](const lab4::Student& s) { return s.grade(); });
        }
        out << "(сортировка устойчива: равные ключи сохраняют исходный порядок)\n";
    } else {
        if (!read_int(in, out, "Порядок: 1 - естественный (оценка, имя), 2 - по имени, 3 - по возрасту (убыв.): ", 1,
                      3, choice))
            return;
        if (choice == 1) {
            lab4::insertion_sort(students);
        } else if (choice == 2) {
            lab4::insertion_sort(students,
                                 [](const lab4::Student& a, const lab4::Student& b) { return a.name() < b.name(); });
        } else {
            lab4::insertion_sort(students,
                                 [](const lab4::Student& a, const lab4::Student& b) { return a.age() > b.age(); });
        }
    }
    print_students(out, "После:", students);
}

void sort_benchmark(std::istream& in, std::ostream& out) {
    long long n;
    if (!read_int(in, out, "Количество элементов (1..20000): ", 1, 20000, n)) return;
    std::mt19937 rng(12345);
    std::uniform_int_distribution<int> dist(0, 1000);
    std::vector<int> base(static_cast<std::size_t>(n));
    std::generate(base.begin(), base.end(), [&] { return dist(rng); });

    auto measure = [&](const char* name, auto&& sorter) {
        std::vector<int> data = base;
        const auto t0 = std::chrono::steady_clock::now();
        sorter(data);
        const auto t1 = std::chrono::steady_clock::now();
        const bool ok = std::is_sorted(data.begin(), data.end());
        out << std::left << std::setw(20) << name << std::right << std::setw(10)
            << std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count() << " мкс  "
            << (ok ? "OK" : "ОШИБКА") << '\n';
    };
    measure("insertion_sort", [](auto& v) { lab4::insertion_sort(v); });
    measure("counting_sort", [](auto& v) { lab4::counting_sort(v); });
    measure("std::sort", [](auto& v) { std::sort(v.begin(), v.end()); });
    measure("std::stable_sort", [](auto& v) { std::stable_sort(v.begin(), v.end()); });
}

void sorting_menu(std::istream& in, std::ostream& out) {
    while (true) {
        out << "\n--- Сортировка ---\n"
               "1. Вставками: std::vector<int> (ввод с клавиатуры)\n"
               "2. Подсчётом: std::vector<int> (ввод с клавиатуры)\n"
               "3. Вставками: C-массив int[10] (случайные числа)\n"
               "4. Подсчётом: C-массив int[10] (случайные числа)\n"
               "5. Вставками: std::vector<Student> (пользовательский класс)\n"
               "6. Подсчётом: std::vector<Student> (ключ - поле объекта)\n"
               "7. Сравнение со std::sort / std::stable_sort\n"
               "0. Назад\n";
        long long choice;
        if (!read_int(in, out, "Выбор: ", 0, 7, choice) || choice == 0) return;
        switch (choice) {
            case 1: sort_int_vector(in, out, false); break;
            case 2: sort_int_vector(in, out, true); break;
            case 3: sort_c_array(out, false); break;
            case 4: sort_c_array(out, true); break;
            case 5: sort_students(in, out, false); break;
            case 6: sort_students(in, out, true); break;
            default: sort_benchmark(in, out); break;
        }
    }
}

// ---------------------------------------------------------------------------
// Граф
// ---------------------------------------------------------------------------

// Вершины в меню задаются номером в порядке обхода.
bool read_vertex(std::istream& in, std::ostream& out, const Graph& g, const std::string& prompt,
                 Graph::const_vertex_iterator& result) {
    if (g.empty()) {
        out << "Граф пуст.\n";
        return false;
    }
    long long index;
    if (!read_int(in, out, prompt + " (0.." + std::to_string(g.vertex_count() - 1) + "): ", 0,
                  static_cast<long long>(g.vertex_count()) - 1, index))
        return false;
    result = std::next(g.vertex_cbegin(), index);
    return true;
}

std::string vertex_name(const Graph& g, Graph::const_vertex_iterator v) {
    return std::to_string(std::distance(g.vertex_cbegin(), v)) + ":" + *v;
}

void print_edge(std::ostream& out, const Graph& g, const Graph::Edge& e) {
    out << "  " << vertex_name(g, e.from()) << " -> " << vertex_name(g, e.to()) << '\n';
}

void fill_demo(Graph& g) {
    g.clear();
    auto a = g.add_vertex("A");
    auto b = g.add_vertex("B");
    auto c = g.add_vertex("C");
    auto d = g.add_vertex("D");
    g.add_edge(a, b);
    g.add_edge(a, c);
    g.add_edge(b, c);
    g.add_edge(c, a);
    g.add_edge(c, d);
    g.add_edge(d, d);
}

void graph_traversals(std::istream& in, std::ostream& out, Graph& g) {
    long long what, dir;
    if (!read_int(in, out, "Что перебирать: 1 - вершины, 2 - рёбра: ", 1, 2, what)) return;
    if (!read_int(in, out, "Направление: 1 - прямое, 2 - обратное: ", 1, 2, dir)) return;
    const Graph& cg = g;  // демонстрируем const-итераторы
    if (what == 1) {
        out << "Вершины:";
        if (dir == 1) {
            std::for_each(cg.vertex_cbegin(), cg.vertex_cend(), [&](const std::string& s) { out << ' ' << s; });
        } else {
            std::for_each(cg.vertex_crbegin(), cg.vertex_crend(), [&](const std::string& s) { out << ' ' << s; });
        }
        out << '\n';
    } else {
        out << "Рёбра:\n";
        if (dir == 1) {
            std::for_each(cg.edge_cbegin(), cg.edge_cend(), [&](const Graph::Edge& e) { print_edge(out, g, e); });
        } else {
            std::for_each(cg.edge_crbegin(), cg.edge_crend(), [&](const Graph::Edge& e) { print_edge(out, g, e); });
        }
    }
}

void graph_neighbors(std::istream& in, std::ostream& out, Graph& g, bool adjacent) {
    Graph::const_vertex_iterator v;
    if (!read_vertex(in, out, g, "Вершина", v)) return;
    long long dir;
    if (!read_int(in, out, "Направление: 1 - прямое, 2 - обратное: ", 1, 2, dir)) return;
    const Graph& cg = g;
    if (adjacent) {
        out << "Смежные вершины " << vertex_name(g, v) << ":";
        auto print = [&](const std::string& s) { out << ' ' << s; };
        if (dir == 1) {
            std::for_each(cg.adjacent_vertex_cbegin(v), cg.adjacent_vertex_cend(v), print);
        } else {
            std::for_each(cg.adjacent_vertex_crbegin(v), cg.adjacent_vertex_crend(v), print);
        }
        out << '\n';
    } else {
        out << "Рёбра, инцидентные " << vertex_name(g, v) << ":\n";
        auto print = [&](const Graph::Edge& e) { print_edge(out, g, e); };
        if (dir == 1) {
            std::for_each(cg.incident_edge_cbegin(v), cg.incident_edge_cend(v), print);
        } else {
            std::for_each(cg.incident_edge_crbegin(v), cg.incident_edge_crend(v), print);
        }
    }
}

void graph_copy_compare(std::ostream& out, Graph& g) {
    Graph copy(g);
    out << "Копия создана конструктором копирования.\n";
    out << "g == copy: " << (g == copy) << ", g != copy: " << (g != copy) << '\n';
    copy.add_vertex("Новая");
    out << "После добавления вершины в копию:\n";
    out << "g == copy: " << (g == copy) << ", g < copy: " << (g < copy) << ", g > copy: " << (g > copy)
        << ", g <= copy: " << (g <= copy) << ", g >= copy: " << (g >= copy) << '\n';
    Graph assigned;
    assigned = copy;
    out << "Присваивание: assigned == copy: " << (assigned == copy) << '\n';
}

void graph_menu(std::istream& in, std::ostream& out) {
    Graph g;
    while (true) {
        out << "\n--- Ориентированный граф (список смежности) ---\n"
               " 1. Добавить вершину            2. Добавить ребро\n"
               " 3. Удалить вершину             4. Удалить ребро\n"
               " 5. Есть ли вершина (по имени)  6. Есть ли ребро\n"
               " 7. Степень вершины             8. Степень ребра\n"
               " 9. Смежные вершины            10. Инцидентные рёбра\n"
               "11. Перебор вершин/рёбер       12. Копирование и сравнение\n"
               "13. Заполнить демо-графом      14. Очистить граф\n"
               "15. Показать граф               0. Назад\n";
        long long choice;
        if (!read_int(in, out, "Выбор: ", 0, 15, choice) || choice == 0) return;
        try {
            Graph::const_vertex_iterator a, b;
            std::string name;
            switch (choice) {
                case 1:
                    if (!read_line(in, out, "Значение вершины: ", name)) return;
                    g.add_vertex(name);
                    out << "Вершина добавлена, номер " << g.vertex_count() - 1 << ".\n";
                    break;
                case 2:
                    if (!read_vertex(in, out, g, "Откуда", a) || !read_vertex(in, out, g, "Куда", b)) break;
                    g.add_edge(a, b);
                    out << "Ребро добавлено.\n";
                    break;
                case 3:
                    if (!read_vertex(in, out, g, "Вершина", a)) break;
                    g.erase_vertex(a);
                    out << "Вершина удалена вместе с инцидентными рёбрами.\n";
                    break;
                case 4: {
                    if (!read_vertex(in, out, g, "Откуда", a) || !read_vertex(in, out, g, "Куда", b)) break;
                    auto e = g.find_edge(a, b);
                    if (e == g.edge_end()) throw GraphError("такого ребра нет");
                    g.erase_edge(e);  // удаление по итератору
                    out << "Ребро удалено.\n";
                    break;
                }
                case 5:
                    if (!read_line(in, out, "Значение вершины: ", name)) return;
                    out << (g.has_vertex(name) ? "Есть.\n" : "Нет.\n");
                    break;
                case 6:
                    if (!read_vertex(in, out, g, "Откуда", a) || !read_vertex(in, out, g, "Куда", b)) break;
                    out << (g.has_edge(a, b) ? "Есть.\n" : "Нет.\n");
                    break;
                case 7:
                    if (!read_vertex(in, out, g, "Вершина", a)) break;
                    out << "Входящая: " << g.in_degree(a) << ", исходящая: " << g.out_degree(a)
                        << ", степень: " << g.degree(a) << '\n';
                    break;
                case 8: {
                    if (!read_vertex(in, out, g, "Откуда", a) || !read_vertex(in, out, g, "Куда", b)) break;
                    auto e = g.find_edge(a, b);
                    if (e == g.edge_end()) throw GraphError("такого ребра нет");
                    out << "Степень ребра: " << g.edge_degree(e) << '\n';
                    break;
                }
                case 9: graph_neighbors(in, out, g, true); break;
                case 10: graph_neighbors(in, out, g, false); break;
                case 11: graph_traversals(in, out, g); break;
                case 12: graph_copy_compare(out, g); break;
                case 13:
                    fill_demo(g);
                    out << "Граф заполнен.\n";
                    break;
                case 14:
                    g.clear();
                    out << "Граф очищен (пуст: " << std::boolalpha << g.empty() << ").\n";
                    break;
                default: out << g << '\n'; break;
            }
        } catch (const std::exception& e) {
            out << "Ошибка: " << e.what() << '\n';
        }
    }
}

}  // namespace

int run(std::istream& in, std::ostream& out) {
    while (true) {
        out << "\n"
               "1. Сортировка (insertion sort, counting sort)\n"
               "2. Граф (ориентированный, список смежности)\n"
               "0. Выход\n";
        long long choice;
        if (!read_int(in, out, "Выбор: ", 0, 2, choice) || choice == 0) return 0;
        if (choice == 1) {
            sorting_menu(in, out);
        } else {
            graph_menu(in, out);
        }
    }
}

}  // namespace lab4::cli

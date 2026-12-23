# Лабораторная работа №4. Обобщённое программирование (вариант 6)

* Задание 1 — **Insertion sort**, **Counting sort** (`include/lab4/sorting.hpp`)
* Задание 2 — **2.1.6 Ориентированный граф (список смежности)** (`include/lab4/directed_graph.hpp`)
* C++17, без внешних зависимостей. Тесты — собственный мини-фреймворк (`tests/test_framework.hpp`).

## Сборка и запуск

```bash
make            # сборка программы -> build/lab4
make run        # консольное меню
make test       # unit-тесты
make coverage   # покрытие по строкам (gcov)
```

или через CMake:

```bash
cmake -B build-cmake && cmake --build build-cmake
ctest --test-dir build-cmake --output-on-failure
```

Меню на русском (UTF-8). В Windows перед запуском: `chcp 65001`.

## Структура

```
include/lab4/sorting.hpp         insertion_sort, counting_sort
include/lab4/student.hpp         пользовательский класс для демонстрации
include/lab4/directed_graph.hpp  DirectedGraph<T>
include/lab4/cli.hpp, src/cli.cpp, src/main.cpp   консольное меню
tests/                           unit-тесты (69 тестов)
```

## Сортировки

```cpp
std::vector<int> v{5, 2, 9};
int arr[] = {3, 1, 2};
lab4::insertion_sort(v);                 // контейнер или C-массив
lab4::insertion_sort(arr, arr + 3);      // пара итераторов
lab4::insertion_sort(students, [](const Student& a, const Student& b){ return a.name() < b.name(); });

lab4::counting_sort(v);                  // ключ = сам элемент (целые числа, в т. ч. отрицательные)
lab4::counting_sort(students, [](const Student& s){ return s.age(); });  // ключ - целое из объекта
```

* **insertion_sort** — двунаправленные итераторы, компаратор (по умолчанию `std::less<>`), устойчивая, O(n²), доп. память O(1).
* **counting_sort** — прямые итераторы, ключ-функция возвращает целое, устойчивая, O(n + k), k = max − min + 1.
  Если k ≥ 10 000 000 — `std::length_error`; при этом (и при исключении из ключ-функции) данные не меняются.
  Сортировка подсчётом по природе работает только с целочисленными ключами — для произвольных типов используется ключ-функция.

## Граф `DirectedGraph<T>`

`T` — тип значения в вершине. Внутреннее представление (`std::list` вершин, у каждой — `std::list` исходящих рёбер)
наружу не раскрывается.

| Возможность | Методы |
|---|---|
| размеры | `empty`, `vertex_count`, `edge_count`, `clear` |
| присутствие | `has_vertex` (по итератору / значению), `has_edge`, `find_vertex`, `find_edge` |
| степени | `degree`, `in_degree`, `out_degree`, `edge_degree` |
| добавление | `add_vertex`, `add_edge` |
| удаление | `erase_vertex(итератор)`, `erase_edge(итератор)`, `erase_edge(from, to)` |
| итераторы | `vertex_*`, `edge_*`, `incident_edge_*(v)`, `adjacent_vertex_*(v)` |
| копирование | конструктор копирования, `operator=`, перемещение, `swap` |
| сравнение | `==  !=  <  >  <=  >=` |
| вывод | `operator<<` (на `std::for_each` и итераторах) |

Для каждого семейства итераторов есть `begin/end`, `cbegin/cend`, `rbegin/rend`, `crbegin/crend`; все итераторы двунаправленные.

Принятые определения:

* **смежные вершины** `v` — концы исходящих рёбер `v → w`;
* **инцидентные рёбра** `v` — все рёбра, где `v` — начало или конец (петля перебирается один раз);
* **степень вершины** = входящая + исходящая (петля считается дважды);
* **степень ребра** = число *других* рёбер, имеющих с ним общую вершину;
* кратные рёбра запрещены (`GraphError`), петли разрешены;
* **сравнение**: графы равны, если совпадают последовательности значений вершин и множества рёбер (по номерам вершин);
  порядок — лексикографический (сначала вершины, затем рёбра). Нужны `operator==` и `operator<` у `T`.

Ошибки (чужой итератор, дубликат ребра, несуществующее ребро) → `lab4::GraphError` (наследник `std::runtime_error`).
Итераторы на удалённые элементы, как и в STL, становятся недействительными.

## Покрытие

`make coverage` — отчёт gcov по строкам `include/lab4` и `src`.

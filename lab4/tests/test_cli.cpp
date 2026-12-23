#include <sstream>
#include <string>

#include "lab4/cli.hpp"
#include "test_framework.hpp"

namespace {

std::string run_script(const std::string& script) {
    std::istringstream in(script);
    std::ostringstream out;
    CHECK_EQ(lab4::cli::run(in, out), 0);
    return out.str();
}

bool contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

}  // namespace

TEST(cli_exit_immediately) {
    const std::string out = run_script("0\n");
    CHECK(contains(out, "Сортировка"));
}

TEST(cli_end_of_input_exits_cleanly) {
    run_script("");
    run_script("1\n");
    run_script("2\n");
    run_script("1\n1\n");  // конец ввода при вводе чисел
}

TEST(cli_invalid_menu_input_is_rejected) {
    const std::string out = run_script("abc\n99\n1 2\n0\n");
    CHECK(contains(out, "Некорректный ввод"));
}

TEST(cli_sorting_vectors) {
    std::string out = run_script("1\n1\n5 3 9 -1 3\n0\n0\n");
    CHECK(contains(out, "После: -1 3 3 5 9"));
    out = run_script("1\n2\n5 3 9 -1 3\n0\n0\n");
    CHECK(contains(out, "После: -1 3 3 5 9"));
    out = run_script("1\n1\nабв\n7 6\n0\n0\n");  // повторный запрос после неверного ввода
    CHECK(contains(out, "После: 6 7"));
    out = run_script("1\n2\n0 1000000000\n0\n0\n");  // слишком большой диапазон
    CHECK(contains(out, "Ошибка"));
}

TEST(cli_sorting_c_arrays) {
    std::string out = run_script("1\n3\n4\n0\n0\n");
    CHECK(contains(out, "После:"));
}

TEST(cli_sorting_students) {
    for (const char* choice : {"1", "2", "3"}) {
        const std::string out = run_script(std::string("1\n5\n") + choice + "\n0\n0\n");
        CHECK(contains(out, "Волков"));
    }
    for (const char* choice : {"1", "2"}) {
        const std::string out = run_script(std::string("1\n6\n") + choice + "\n0\n0\n");
        CHECK(contains(out, "устойчива"));
    }
}

TEST(cli_sorting_benchmark) {
    const std::string out = run_script("1\n7\n500\n0\n0\n");
    CHECK(contains(out, "insertion_sort"));
    CHECK(contains(out, "std::stable_sort"));
    CHECK(!contains(out, "ОШИБКА"));
}

TEST(cli_sorting_menu_eof_in_subdialogs) {
    for (const char* script : {"1\n5\n", "1\n6\n", "1\n7\n", "1\n5\n9\n", "1\n6\n9\n"}) run_script(script);
}

TEST(cli_graph_demo_and_show) {
    const std::string out = run_script("2\n13\n15\n0\n0\n");
    CHECK(contains(out, "DirectedGraph: 4 vertices, 6 edges"));
    CHECK(contains(out, "edges: 0->1, 0->2"));
}

TEST(cli_graph_add_and_remove) {
    // добавить 2 вершины и ребро, проверить, удалить ребро, удалить вершину, очистить
    const std::string out = run_script(
        "2\n"
        "1\nx\n1\ny\n"   // две вершины
        "5\nx\n5\nq\n"   // есть/нет вершины
        "2\n0\n1\n"      // ребро 0->1
        "6\n0\n1\n6\n1\n0\n"  // есть/нет ребра
        "2\n0\n1\n"      // дубликат -> ошибка
        "4\n0\n1\n"      // удалить ребро
        "4\n0\n1\n"      // повторное удаление -> ошибка
        "3\n0\n"         // удалить вершину
        "14\n"           // очистить
        "0\n0\n");
    CHECK(contains(out, "Вершина добавлена, номер 1"));
    CHECK(contains(out, "Есть."));
    CHECK(contains(out, "Нет."));
    CHECK(contains(out, "Ребро добавлено."));
    CHECK(contains(out, "Ребро удалено."));
    CHECK(contains(out, "Вершина удалена"));
    CHECK(contains(out, "Граф очищен"));
    CHECK(contains(out, "Ошибка"));
}

TEST(cli_graph_degrees_and_neighbors) {
    const std::string out = run_script(
        "2\n13\n"
        "7\n2\n"          // степень вершины C
        "8\n0\n1\n"       // степень ребра A->B
        "8\n1\n0\n"       // нет такого ребра -> ошибка
        "9\n0\n1\n9\n0\n2\n"      // смежные: прямо, обратно
        "10\n2\n1\n10\n2\n2\n"    // инцидентные: прямо, обратно
        "0\n0\n");
    CHECK(contains(out, "Входящая: 2, исходящая: 2, степень: 4"));
    CHECK(contains(out, "Степень ребра: 3"));
    CHECK(contains(out, "Смежные вершины 0:A: B C"));
    CHECK(contains(out, "Смежные вершины 0:A: C B"));
    CHECK(contains(out, "Рёбра, инцидентные 2:C:"));
}

TEST(cli_graph_traversals) {
    const std::string out = run_script(
        "2\n13\n"
        "11\n1\n1\n11\n1\n2\n"   // вершины: прямо, обратно
        "11\n2\n1\n11\n2\n2\n"   // рёбра: прямо, обратно
        "0\n0\n");
    CHECK(contains(out, "Вершины: A B C D"));
    CHECK(contains(out, "Вершины: D C B A"));
    CHECK(contains(out, "Рёбра:"));
}

TEST(cli_graph_copy_and_compare) {
    const std::string out = run_script("2\n13\n12\n0\n0\n");
    CHECK(contains(out, "g == copy: 1"));
    CHECK(contains(out, "g < copy: 1"));
    CHECK(contains(out, "assigned == copy: 1"));
}

TEST(cli_graph_empty_graph_operations) {
    const std::string out = run_script("2\n2\n3\n4\n6\n7\n8\n9\n10\n11\n1\n1\n15\n0\n0\n");
    CHECK(contains(out, "Граф пуст."));
    CHECK(contains(out, "0 vertices"));
}

TEST(cli_graph_eof_in_subdialogs) {
    for (const char* script : {"2\n1\n", "2\n5\n", "2\n13\n2\n", "2\n13\n2\n0\n", "2\n13\n3\n", "2\n13\n4\n0\n",
                               "2\n13\n6\n0\n", "2\n13\n7\n", "2\n13\n8\n0\n", "2\n13\n9\n0\n", "2\n13\n9\n0\n1\n",
                               "2\n13\n10\n0\n", "2\n13\n11\n", "2\n13\n11\n1\n", "2\n13\n4\n"})
        run_script(script);
}

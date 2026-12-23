#include <algorithm>
#include <iterator>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "lab4/directed_graph.hpp"
#include "lab4/student.hpp"
#include "test_framework.hpp"

using Graph = lab4::DirectedGraph<std::string>;
using lab4::GraphError;

namespace {

// a -> b, a -> c, b -> c, c -> a, c -> d, d -> d (петля); вершины a, b, c, d
struct Fixture {
    Graph g;
    Graph::vertex_iterator a, b, c, d;
    Fixture() {
        a = g.add_vertex("a");
        b = g.add_vertex("b");
        c = g.add_vertex("c");
        d = g.add_vertex("d");
        g.add_edge(a, b);
        g.add_edge(a, c);
        g.add_edge(b, c);
        g.add_edge(c, a);
        g.add_edge(c, d);
        g.add_edge(d, d);
    }
};

std::string edge_str(const Graph::Edge& e) { return *e.from() + *e.to(); }

template <class It>
std::vector<std::string> edges_of(It first, It last) {
    std::vector<std::string> result;
    for (; first != last; ++first) result.push_back(edge_str(*first));
    return result;
}

template <class It>
std::vector<std::string> values_of(It first, It last) {
    return std::vector<std::string>(first, last);
}

using V = std::vector<std::string>;

}  // namespace

TEST(graph_default_is_empty) {
    Graph g;
    CHECK(g.empty());
    CHECK_EQ(g.vertex_count(), 0u);
    CHECK_EQ(g.edge_count(), 0u);
    CHECK(g.vertex_begin() == g.vertex_end());
    CHECK(g.edge_begin() == g.edge_end());
    CHECK(g.edge_rbegin() == g.edge_rend());
}

TEST(graph_add_vertices_and_edges_counts) {
    Fixture f;
    CHECK(!f.g.empty());
    CHECK_EQ(f.g.vertex_count(), 4u);
    CHECK_EQ(f.g.edge_count(), 6u);
}

TEST(graph_add_vertex_rvalue_and_lvalue) {
    Graph g;
    std::string s = "lvalue";
    auto it1 = g.add_vertex(s);
    auto it2 = g.add_vertex(std::string("rvalue"));
    CHECK_EQ(*it1, std::string("lvalue"));
    CHECK_EQ(*it2, std::string("rvalue"));
    CHECK_EQ(it2->size(), 6u);
}

TEST(graph_has_vertex_and_find) {
    Fixture f;
    CHECK(f.g.has_vertex(f.a));
    CHECK(!f.g.has_vertex(f.g.vertex_end()));
    CHECK(f.g.has_vertex(std::string("c")));
    CHECK(!f.g.has_vertex(std::string("zzz")));
    CHECK(*f.g.find_vertex("b") == "b");
    CHECK(f.g.find_vertex("nope") == f.g.vertex_end());
    const Graph& cg = f.g;
    CHECK(*cg.find_vertex("d") == "d");
    Graph other;
    auto foreign = other.add_vertex("a");
    CHECK(!f.g.has_vertex(foreign));
}

TEST(graph_has_edge_and_find_edge) {
    Fixture f;
    CHECK(f.g.has_edge(f.a, f.b));
    CHECK(!f.g.has_edge(f.b, f.a));  // рёбра ориентированные
    CHECK(f.g.has_edge(f.d, f.d));   // петля
    auto e = f.g.find_edge(f.c, f.d);
    CHECK(e != f.g.edge_end());
    CHECK_EQ(edge_str(*e), std::string("cd"));
    CHECK(f.g.find_edge(f.b, f.a) == f.g.edge_end());
    const Graph& cg = f.g;
    CHECK(cg.find_edge(f.a, f.c) != cg.edge_end());
}

TEST(graph_degrees) {
    Fixture f;
    CHECK_EQ(f.g.out_degree(f.a), 2u);
    CHECK_EQ(f.g.in_degree(f.a), 1u);
    CHECK_EQ(f.g.degree(f.a), 3u);
    CHECK_EQ(f.g.degree(f.b), 2u);  // b->c, a->b
    CHECK_EQ(f.g.degree(f.c), 4u);  // c->a, c->d, a->c, b->c
    CHECK_EQ(f.g.degree(f.d), 3u);  // c->d + петля (учитывается дважды)
}

TEST(graph_edge_degree) {
    Fixture f;
    // a->b касается вершин a и b: a->c, b->c, c->a
    CHECK_EQ(f.g.edge_degree(f.g.find_edge(f.a, f.b)), 3u);
    // петля d->d: c->d
    CHECK_EQ(f.g.edge_degree(f.g.find_edge(f.d, f.d)), 1u);
    // c->d: a->c, b->c, c->a, d->d
    CHECK_EQ(f.g.edge_degree(f.g.find_edge(f.c, f.d)), 4u);
    // противоположное ребро касается тех же вершин и считается один раз
    Graph g;
    auto x = g.add_vertex("x");
    auto y = g.add_vertex("y");
    g.add_edge(x, y);
    g.add_edge(y, x);
    CHECK_EQ(g.edge_degree(g.edge_begin()), 1u);
}

TEST(graph_vertex_iterators_forward_backward) {
    Fixture f;
    CHECK((values_of(f.g.vertex_begin(), f.g.vertex_end()) == V{"a", "b", "c", "d"}));
    CHECK((values_of(f.g.vertex_rbegin(), f.g.vertex_rend()) == V{"d", "c", "b", "a"}));
    const Graph& cg = f.g;
    CHECK((values_of(cg.vertex_begin(), cg.vertex_end()) == V{"a", "b", "c", "d"}));
    CHECK((values_of(cg.vertex_cbegin(), cg.vertex_cend()) == V{"a", "b", "c", "d"}));
    CHECK((values_of(cg.vertex_rbegin(), cg.vertex_rend()) == V{"d", "c", "b", "a"}));
    CHECK((values_of(cg.vertex_crbegin(), cg.vertex_crend()) == V{"d", "c", "b", "a"}));
}

TEST(graph_vertex_iterator_operations) {
    Fixture f;
    auto it = f.g.vertex_begin();
    CHECK_EQ(*it++, std::string("a"));
    CHECK_EQ(*it, std::string("b"));
    CHECK_EQ(*++it, std::string("c"));
    CHECK_EQ(*it--, std::string("c"));
    CHECK_EQ(*--it, std::string("a"));
    *it = "renamed";  // не-const итератор позволяет менять значение
    CHECK_EQ(*f.a, std::string("renamed"));
    CHECK_EQ(it->size(), 7u);
    Graph::const_vertex_iterator cit = it;  // преобразование в const
    CHECK(cit == it);
    CHECK(it == cit);
    CHECK(cit != f.g.vertex_cend());
    CHECK_EQ(cit->size(), 7u);
    Graph::vertex_iterator def;
    (void)def;
}

TEST(graph_edge_iterators_forward_backward) {
    Fixture f;
    const V forward{"ab", "ac", "bc", "ca", "cd", "dd"};
    CHECK((edges_of(f.g.edge_begin(), f.g.edge_end()) == forward));
    V backward(forward.rbegin(), forward.rend());
    CHECK((edges_of(f.g.edge_rbegin(), f.g.edge_rend()) == backward));
    const Graph& cg = f.g;
    CHECK((edges_of(cg.edge_begin(), cg.edge_end()) == forward));
    CHECK((edges_of(cg.edge_cbegin(), cg.edge_cend()) == forward));
    CHECK((edges_of(cg.edge_rbegin(), cg.edge_rend()) == backward));
    CHECK((edges_of(cg.edge_crbegin(), cg.edge_crend()) == backward));
}

TEST(graph_edge_iterator_operations) {
    Fixture f;
    auto it = f.g.edge_begin();
    CHECK_EQ(edge_str(*it++), std::string("ab"));
    CHECK_EQ(edge_str(*it), std::string("ac"));
    CHECK_EQ(it->values().first, std::string("a"));
    CHECK_EQ(it->values().second, std::string("c"));
    ++it;
    CHECK_EQ(edge_str(*it--), std::string("bc"));
    CHECK_EQ(edge_str(*it), std::string("ac"));
    auto end = f.g.edge_end();
    --end;
    CHECK_EQ(edge_str(*end), std::string("dd"));
    Graph::const_edge_iterator cit = it;
    CHECK(cit == it);
    CHECK(!(cit != it));
    Graph::edge_iterator def;
    CHECK(def == Graph::edge_iterator());
}

TEST(graph_edge_iterator_skips_vertices_without_edges) {
    Graph g;
    auto a = g.add_vertex("a");
    g.add_vertex("empty1");
    auto c = g.add_vertex("c");
    g.add_vertex("empty2");
    g.add_edge(a, c);
    g.add_edge(c, a);
    CHECK((edges_of(g.edge_begin(), g.edge_end()) == V{"ac", "ca"}));
    CHECK((edges_of(g.edge_rbegin(), g.edge_rend()) == V{"ca", "ac"}));
    Graph only_empty;
    only_empty.add_vertex("x");
    CHECK(only_empty.edge_begin() == only_empty.edge_end());
}

TEST(graph_incident_edge_iterators) {
    Fixture f;
    CHECK((edges_of(f.g.incident_edge_begin(f.a), f.g.incident_edge_end(f.a)) == V{"ab", "ac", "ca"}));
    CHECK((edges_of(f.g.incident_edge_rbegin(f.a), f.g.incident_edge_rend(f.a)) == V{"ca", "ac", "ab"}));
    // петля перебирается один раз
    CHECK((edges_of(f.g.incident_edge_begin(f.d), f.g.incident_edge_end(f.d)) == V{"cd", "dd"}));
    const Graph& cg = f.g;
    CHECK((edges_of(cg.incident_edge_begin(f.b), cg.incident_edge_end(f.b)) == V{"ab", "bc"}));
    CHECK((edges_of(cg.incident_edge_cbegin(f.b), cg.incident_edge_cend(f.b)) == V{"ab", "bc"}));
    CHECK((edges_of(cg.incident_edge_rbegin(f.b), cg.incident_edge_rend(f.b)) == V{"bc", "ab"}));
    CHECK((edges_of(cg.incident_edge_crbegin(f.b), cg.incident_edge_crend(f.b)) == V{"bc", "ab"}));
}

TEST(graph_incident_edge_iterator_operations) {
    Fixture f;
    auto it = f.g.incident_edge_begin(f.c);
    CHECK_EQ(edge_str(*it++), std::string("ac"));
    CHECK_EQ(edge_str(*it), std::string("bc"));
    CHECK_EQ(it->values().first, std::string("b"));
    ++it;
    CHECK_EQ(edge_str(*it--), std::string("ca"));
    CHECK_EQ(edge_str(*--it), std::string("ac"));
    Graph::const_incident_edge_iterator cit = it;
    CHECK(cit == it);
    CHECK(cit != f.g.incident_edge_end(f.c));
    // у изолированной вершины нет инцидентных рёбер
    Graph g;
    auto lone = g.add_vertex("lone");
    CHECK(g.incident_edge_begin(lone) == g.incident_edge_end(lone));
}

TEST(graph_adjacent_vertex_iterators) {
    Fixture f;
    CHECK((values_of(f.g.adjacent_vertex_begin(f.a), f.g.adjacent_vertex_end(f.a)) == V{"b", "c"}));
    CHECK((values_of(f.g.adjacent_vertex_rbegin(f.a), f.g.adjacent_vertex_rend(f.a)) == V{"c", "b"}));
    CHECK((values_of(f.g.adjacent_vertex_begin(f.d), f.g.adjacent_vertex_end(f.d)) == V{"d"}));
    const Graph& cg = f.g;
    CHECK((values_of(cg.adjacent_vertex_begin(f.c), cg.adjacent_vertex_end(f.c)) == V{"a", "d"}));
    CHECK((values_of(cg.adjacent_vertex_cbegin(f.c), cg.adjacent_vertex_cend(f.c)) == V{"a", "d"}));
    CHECK((values_of(cg.adjacent_vertex_rbegin(f.c), cg.adjacent_vertex_rend(f.c)) == V{"d", "a"}));
    CHECK((values_of(cg.adjacent_vertex_crbegin(f.c), cg.adjacent_vertex_crend(f.c)) == V{"d", "a"}));
}

TEST(graph_adjacent_vertex_iterator_operations) {
    Fixture f;
    auto it = f.g.adjacent_vertex_begin(f.a);
    CHECK_EQ(*it++, std::string("b"));
    CHECK_EQ(*it, std::string("c"));
    CHECK(it.vertex() == f.c);  // итератор на саму вершину
    CHECK_EQ(*it--, std::string("c"));
    CHECK_EQ(*it, std::string("b"));
    *it = "B";  // изменяем значение смежной вершины через не-const итератор
    CHECK_EQ(*f.b, std::string("B"));
    CHECK_EQ(it->size(), 1u);
    Graph::const_adjacent_vertex_iterator cit = it;
    CHECK(cit == it);
    CHECK(cit != f.g.adjacent_vertex_end(f.a));
    CHECK(cit.vertex() == f.b);
}

TEST(graph_erase_edge_by_iterator) {
    Fixture f;
    auto next = f.g.erase_edge(f.g.find_edge(f.a, f.c));
    CHECK_EQ(edge_str(*next), std::string("bc"));
    CHECK_EQ(f.g.edge_count(), 5u);
    CHECK(!f.g.has_edge(f.a, f.c));
    // удаление последнего ребра вершины - переход к следующей вершине с рёбрами
    next = f.g.erase_edge(f.g.find_edge(f.b, f.c));
    CHECK_EQ(edge_str(*next), std::string("ca"));
    // удаление самого последнего ребра - end()
    next = f.g.erase_edge(f.g.find_edge(f.d, f.d));
    CHECK(next == f.g.edge_end());
    CHECK_EQ(f.g.edge_count(), 3u);
}

TEST(graph_erase_edge_by_vertices) {
    Fixture f;
    f.g.erase_edge(f.a, f.b);
    CHECK(!f.g.has_edge(f.a, f.b));
    CHECK_EQ(f.g.edge_count(), 5u);
    CHECK_THROWS(f.g.erase_edge(f.a, f.b), GraphError);
}

TEST(graph_erase_vertex_removes_incident_edges) {
    Fixture f;
    auto next = f.g.erase_vertex(f.c);  // удаляет a->c, b->c, c->a, c->d
    CHECK_EQ(*next, std::string("d"));
    CHECK_EQ(f.g.vertex_count(), 3u);
    CHECK_EQ(f.g.edge_count(), 2u);  // остались a->b и d->d
    CHECK((edges_of(f.g.edge_begin(), f.g.edge_end()) == V{"ab", "dd"}));
    // вершина с петлёй
    next = f.g.erase_vertex(f.d);
    CHECK(next == f.g.vertex_end());
    CHECK_EQ(f.g.edge_count(), 1u);
}

TEST(graph_erase_all_vertices) {
    Fixture f;
    while (!f.g.empty()) f.g.erase_vertex(f.g.vertex_begin());
    CHECK_EQ(f.g.edge_count(), 0u);
    CHECK(f.g.edge_begin() == f.g.edge_end());
}

TEST(graph_clear) {
    Fixture f;
    f.g.clear();
    CHECK(f.g.empty());
    CHECK_EQ(f.g.edge_count(), 0u);
    f.g.add_vertex("again");
    CHECK_EQ(f.g.vertex_count(), 1u);
}

TEST(graph_errors) {
    Fixture f;
    Graph other;
    auto foreign = other.add_vertex("x");
    CHECK_THROWS(f.g.add_edge(f.a, f.b), GraphError);  // дубликат
    CHECK_THROWS(f.g.add_edge(f.a, foreign), GraphError);
    CHECK_THROWS(f.g.add_edge(f.g.vertex_end(), f.a), GraphError);
    CHECK_THROWS(f.g.erase_vertex(foreign), GraphError);
    CHECK_THROWS(f.g.erase_vertex(f.g.vertex_end()), GraphError);
    CHECK_THROWS(f.g.has_edge(foreign, f.a), GraphError);
    CHECK_THROWS(f.g.find_edge(f.a, foreign), GraphError);
    CHECK_THROWS(f.g.degree(foreign), GraphError);
    CHECK_THROWS(f.g.out_degree(foreign), GraphError);
    CHECK_THROWS(f.g.in_degree(foreign), GraphError);
    CHECK_THROWS(f.g.erase_edge(f.g.edge_end()), GraphError);
    CHECK_THROWS(f.g.edge_degree(f.g.edge_end()), GraphError);
    CHECK_THROWS(f.g.erase_edge(other.edge_begin()), GraphError);
    CHECK_THROWS(f.g.incident_edge_begin(foreign), GraphError);
    CHECK_THROWS(f.g.incident_edge_end(foreign), GraphError);
    CHECK_THROWS(f.g.adjacent_vertex_begin(foreign), GraphError);
    CHECK_THROWS(f.g.adjacent_vertex_end(foreign), GraphError);
    // состояние графа после неудачных операций не изменилось
    CHECK_EQ(f.g.vertex_count(), 4u);
    CHECK_EQ(f.g.edge_count(), 6u);
}

TEST(graph_exception_type_is_runtime_error) {
    Graph g;
    CHECK_THROWS(g.erase_vertex(g.vertex_end()), std::runtime_error);
}

TEST(graph_copy_constructor_is_deep) {
    Fixture f;
    Graph copy(f.g);
    CHECK(copy == f.g);
    CHECK_EQ(copy.edge_count(), 6u);
    copy.add_vertex("extra");
    *copy.vertex_begin() = "changed";
    CHECK_EQ(f.g.vertex_count(), 4u);
    CHECK_EQ(*f.a, std::string("a"));
    // рёбра копии указывают на вершины копии, а не оригинала
    for (auto e = copy.edge_begin(); e != copy.edge_end(); ++e) {
        CHECK(copy.has_vertex(e->from()));
        CHECK(copy.has_vertex(e->to()));
    }
    CHECK_EQ(*copy.edge_begin()->from(), std::string("changed"));
    Graph empty_copy{Graph()};
    CHECK(empty_copy.empty());
}

TEST(graph_copy_assignment) {
    Fixture f;
    Graph g;
    g.add_vertex("old");
    g = f.g;
    CHECK(g == f.g);
    g = g;  // самоприсваивание
    CHECK(g == f.g);
    g.erase_vertex(g.vertex_begin());
    CHECK(g != f.g);
    CHECK_EQ(f.g.vertex_count(), 4u);
}

TEST(graph_move_operations) {
    Fixture f;
    Graph original(f.g);
    Graph moved(std::move(f.g));
    CHECK(moved == original);
    CHECK(f.g.empty());
    CHECK_EQ(f.g.edge_count(), 0u);
    Graph assigned;
    assigned.add_vertex("tmp");
    assigned = std::move(moved);
    CHECK(assigned == original);
    Graph& alias = assigned;
    assigned = std::move(alias);  // самоперемещение не должно ломать граф
    CHECK(assigned == original);
    Graph a, b;
    a.add_vertex("1");
    b.add_vertex("2");
    b.add_vertex("3");
    a.swap(b);
    CHECK_EQ(a.vertex_count(), 2u);
    CHECK_EQ(b.vertex_count(), 1u);
}

TEST(graph_comparisons) {
    Fixture f1, f2;
    CHECK(f1.g == f2.g);
    CHECK(!(f1.g != f2.g));
    CHECK(!(f1.g < f2.g));
    CHECK(!(f1.g > f2.g));
    CHECK(f1.g <= f2.g);
    CHECK(f1.g >= f2.g);

    // отличие в значении вершины
    Graph g1, g2;
    g1.add_vertex("a");
    g2.add_vertex("b");
    CHECK(g1 != g2);
    CHECK(g1 < g2);
    CHECK(g2 > g1);
    CHECK(g1 <= g2);
    CHECK(g2 >= g1);
    CHECK(!(g2 < g1));

    // разное число вершин: префикс меньше
    Graph shorter;
    shorter.add_vertex("a");
    Graph longer(shorter);
    longer.add_vertex("z");
    CHECK(shorter < longer);
    CHECK(shorter != longer);

    // одинаковые вершины, разные рёбра
    Graph e1, e2;
    auto a1 = e1.add_vertex("a");
    auto b1 = e1.add_vertex("b");
    auto a2 = e2.add_vertex("a");
    auto b2 = e2.add_vertex("b");
    e1.add_edge(a1, b1);
    e2.add_edge(b2, a2);
    CHECK(e1 != e2);
    CHECK(e1 < e2);  // (0,1) < (1,0)
    CHECK(e2 > e1);
    // одинаковое число рёбер/вершин, но другая структура
    e2.erase_edge(b2, a2);
    e2.add_edge(a2, b2);
    CHECK(e1 == e2);
    // разное число рёбер
    e2.add_edge(b2, a2);
    CHECK(e1 != e2);
}

TEST(graph_equality_independent_of_edge_insertion_order) {
    Graph g1, g2;
    auto a1 = g1.add_vertex("a");
    auto b1 = g1.add_vertex("b");
    auto a2 = g2.add_vertex("a");
    auto b2 = g2.add_vertex("b");
    g1.add_edge(a1, b1);
    g1.add_edge(b1, a1);
    g2.add_edge(b2, a2);
    g2.add_edge(a2, b2);
    CHECK(g1 == g2);
}

TEST(graph_output_operator) {
    Fixture f;
    std::ostringstream os;
    os << f.g;
    const std::string expected =
        "DirectedGraph: 4 vertices, 6 edges\n"
        "vertices: 0:a, 1:b, 2:c, 3:d\n"
        "edges: 0->1, 0->2, 1->2, 2->0, 2->3, 3->3";
    CHECK_EQ(os.str(), expected);
    std::ostringstream empty_os;
    empty_os << Graph();
    CHECK_EQ(empty_os.str(), std::string("DirectedGraph: 0 vertices, 0 edges\nvertices:\nedges:"));
}

TEST(graph_with_user_defined_type) {
    lab4::DirectedGraph<lab4::Student> g;
    auto s1 = g.add_vertex(lab4::Student("Анна", 20, 8));
    auto s2 = g.add_vertex(lab4::Student("Борис", 21, 6));
    g.add_edge(s1, s2);
    CHECK(g.has_vertex(lab4::Student("Борис", 21, 6)));
    CHECK(g.has_edge(s1, s2));
    CHECK_EQ(s1->name(), std::string("Анна"));
    std::ostringstream os;
    os << g;
    CHECK(os.str().find("Борис") != std::string::npos);
}

TEST(graph_works_with_standard_algorithms) {
    Fixture f;
    auto n = std::count_if(f.g.edge_begin(), f.g.edge_end(), [](const Graph::Edge& e) { return *e.from() == "c"; });
    CHECK_EQ(n, 2);
    auto it = std::find(f.g.vertex_begin(), f.g.vertex_end(), std::string("c"));
    CHECK(it == f.c);
    CHECK_EQ(std::distance(f.g.vertex_begin(), f.g.vertex_end()), 4);
    std::string joined;
    std::for_each(f.g.vertex_rbegin(), f.g.vertex_rend(), [&](const std::string& s) { joined += s; });
    CHECK_EQ(joined, std::string("dcba"));
}

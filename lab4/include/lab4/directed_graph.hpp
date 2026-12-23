#pragma once

// Задание 2, вариант 2.1.6: ориентированный граф, представление - списки смежности.
//
// Внутреннее устройство (наружу не раскрывается):
//   std::list<Node> nodes_;           список вершин
//   Node { T value; std::list<Edge> out; }   у каждой вершины - список исходящих рёбер
//   Edge { Node* from; Node* to; }
// std::list не инвалидирует итераторы и указатели при вставке/удалении
// других элементов, поэтому рёбра хранят прямые указатели на вершины.
//
// Терминология:
//   * смежные вершины вершины v - вершины w, для которых есть ребро v -> w;
//   * инцидентные рёбра вершины v - все рёбра, у которых v - начало или конец
//     (петля v -> v перебирается один раз);
//   * степень вершины = входящая + исходящая (петля считается дважды);
//   * степень ребра = число ДРУГИХ рёбер, имеющих с ним общую вершину.
//
// Итераторы (все двунаправленные): вершин, рёбер, инцидентных рёбер, смежных
// вершин; у каждого есть const-вариант и reverse-варианты.
// Рёбра неизменяемы, поэтому *edge_iterator всегда даёт const Edge&.

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <list>
#include <ostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace lab4 {

// Ошибка использования графа (неверный итератор, дубликат ребра и т. п.).
class GraphError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

template <class T>
class DirectedGraph {
    struct Node;
    using NodeList = std::list<Node>;

public:
    using value_type = T;
    using reference = T&;
    using const_reference = const T&;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;

    // ------------------------------------------------------------------
    // Ребро (только для чтения)
    // ------------------------------------------------------------------
    template <bool IsConst>
    class VertexIter;

    using vertex_iterator = VertexIter<false>;
    using const_vertex_iterator = VertexIter<true>;
    using reverse_vertex_iterator = std::reverse_iterator<vertex_iterator>;
    using const_reverse_vertex_iterator = std::reverse_iterator<const_vertex_iterator>;

    class Edge {
    public:
        // Вершина-начало и вершина-конец ребра.
        const_vertex_iterator from() const { return const_vertex_iterator(typename NodeList::const_iterator(from_->self)); }
        const_vertex_iterator to() const { return const_vertex_iterator(typename NodeList::const_iterator(to_->self)); }
        // Значения вершин в виде пары (аналог std::pair).
        std::pair<const T&, const T&> values() const { return {from_->value, to_->value}; }

    private:
        friend class DirectedGraph;
        Edge(Node* from, Node* to) : from_(from), to_(to) {}
        Node* from_;
        Node* to_;
    };

private:
    struct Node {
        explicit Node(const T& v) : value(v) {}
        explicit Node(T&& v) : value(std::move(v)) {}
        T value;
        std::list<Edge> out;
        typename NodeList::iterator self;
    };

    using EdgeList = std::list<Edge>;

public:
    // ------------------------------------------------------------------
    // Итератор вершин
    // ------------------------------------------------------------------
    template <bool IsConst>
    class VertexIter {
        using Base = std::conditional_t<IsConst, typename NodeList::const_iterator, typename NodeList::iterator>;

    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = std::conditional_t<IsConst, const T*, T*>;
        using reference = std::conditional_t<IsConst, const T&, T&>;

        VertexIter() = default;
        template <bool C = IsConst, std::enable_if_t<C, int> = 0>
        VertexIter(const VertexIter<false>& other) : it_(other.it_) {}

        reference operator*() const { return it_->value; }
        pointer operator->() const { return &it_->value; }
        VertexIter& operator++() { ++it_; return *this; }
        VertexIter operator++(int) { VertexIter old(*this); ++it_; return old; }
        VertexIter& operator--() { --it_; return *this; }
        VertexIter operator--(int) { VertexIter old(*this); --it_; return old; }

        friend bool operator==(const VertexIter& a, const VertexIter& b) { return a.it_ == b.it_; }
        friend bool operator!=(const VertexIter& a, const VertexIter& b) { return !(a == b); }

    private:
        friend class DirectedGraph;
        friend class Edge;
        template <bool>
        friend class VertexIter;
        template <bool>
        friend class AdjacentIter;
        explicit VertexIter(Base it) : it_(it) {}
        Base it_{};
    };

    // ------------------------------------------------------------------
    // Итератор всех рёбер: обходит вершины, внутри каждой - её исходящие рёбра
    // ------------------------------------------------------------------
    template <bool IsConst>
    class EdgeIter {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = Edge;
        using difference_type = std::ptrdiff_t;
        using pointer = const Edge*;
        using reference = const Edge&;

        EdgeIter() = default;
        template <bool C = IsConst, std::enable_if_t<C, int> = 0>
        EdgeIter(const EdgeIter<false>& other) : nodes_(other.nodes_), node_(other.node_), edge_(other.edge_) {}

        reference operator*() const { return *edge_; }
        pointer operator->() const { return &*edge_; }

        EdgeIter& operator++() {
            ++edge_;
            skip_empty_forward();
            return *this;
        }
        EdgeIter operator++(int) { EdgeIter old(*this); ++*this; return old; }

        EdgeIter& operator--() {
            if (node_ != nodes_->end() && edge_ != node_->out.cbegin()) {
                --edge_;
                return *this;
            }
            // Ищем предыдущую вершину, у которой есть исходящие рёбра.
            while (node_ != nodes_->begin()) {
                --node_;
                if (!node_->out.empty()) {
                    edge_ = std::prev(node_->out.cend());
                    break;
                }
            }
            return *this;
        }
        EdgeIter operator--(int) { EdgeIter old(*this); --*this; return old; }

        friend bool operator==(const EdgeIter& a, const EdgeIter& b) {
            return a.node_ == b.node_ && (a.is_end() || a.edge_ == b.edge_);
        }
        friend bool operator!=(const EdgeIter& a, const EdgeIter& b) { return !(a == b); }

    private:
        friend class DirectedGraph;
        template <bool>
        friend class EdgeIter;
        template <bool>
        friend class IncidentEdgeIter;

        EdgeIter(const NodeList* nodes, typename NodeList::const_iterator node, typename EdgeList::const_iterator edge)
            : nodes_(nodes), node_(node), edge_(edge) {}

        // Внутреннее "снятие const": рёбра неизменяемы, поэтому итераторы
        // отличаются только типом.
        EdgeIter(const EdgeIter<true>& other, int)
            : nodes_(other.nodes_), node_(other.node_), edge_(other.edge_) {}

        bool is_end() const { return nodes_ == nullptr || node_ == nodes_->end(); }

        // Если текущее ребро - "конец списка вершины", переходим к следующей непустой вершине.
        void skip_empty_forward() {
            while (node_ != nodes_->end() && edge_ == node_->out.cend()) {
                ++node_;
                edge_ = (node_ != nodes_->end()) ? node_->out.cbegin() : typename EdgeList::const_iterator();
            }
        }

        const NodeList* nodes_ = nullptr;
        typename NodeList::const_iterator node_{};
        typename EdgeList::const_iterator edge_{};
    };

    // ------------------------------------------------------------------
    // Итератор рёбер, инцидентных вершине (фильтр поверх EdgeIter)
    // ------------------------------------------------------------------
    template <bool IsConst>
    class IncidentEdgeIter {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = Edge;
        using difference_type = std::ptrdiff_t;
        using pointer = const Edge*;
        using reference = const Edge&;

        IncidentEdgeIter() = default;
        template <bool C = IsConst, std::enable_if_t<C, int> = 0>
        IncidentEdgeIter(const IncidentEdgeIter<false>& other)
            : current_(other.current_), last_(other.last_), vertex_(other.vertex_) {}

        reference operator*() const { return *current_; }
        pointer operator->() const { return &*current_; }

        IncidentEdgeIter& operator++() {
            ++current_;
            settle();
            return *this;
        }
        IncidentEdgeIter operator++(int) { IncidentEdgeIter old(*this); ++*this; return old; }

        IncidentEdgeIter& operator--() {
            do {
                --current_;
            } while (!matches(*current_));
            return *this;
        }
        IncidentEdgeIter operator--(int) { IncidentEdgeIter old(*this); --*this; return old; }

        friend bool operator==(const IncidentEdgeIter& a, const IncidentEdgeIter& b) { return a.current_ == b.current_; }
        friend bool operator!=(const IncidentEdgeIter& a, const IncidentEdgeIter& b) { return !(a == b); }

    private:
        friend class DirectedGraph;
        template <bool>
        friend class IncidentEdgeIter;

        IncidentEdgeIter(EdgeIter<IsConst> current, EdgeIter<IsConst> last, const Node* vertex)
            : current_(current), last_(last), vertex_(vertex) {}

        IncidentEdgeIter(const IncidentEdgeIter<true>& other, int)
            : current_(other.current_, 0), last_(other.last_, 0), vertex_(other.vertex_) {}

        bool matches(const Edge& e) const { return e.from_ == vertex_ || e.to_ == vertex_; }
        void settle() {
            while (current_ != last_ && !matches(*current_)) {
                ++current_;
            }
        }

        EdgeIter<IsConst> current_;
        EdgeIter<IsConst> last_;
        const Node* vertex_ = nullptr;
    };

    // ------------------------------------------------------------------
    // Итератор смежных вершин (концы исходящих рёбер)
    // ------------------------------------------------------------------
    template <bool IsConst>
    class AdjacentIter {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = std::conditional_t<IsConst, const T*, T*>;
        using reference = std::conditional_t<IsConst, const T&, T&>;
        using vertex_type = std::conditional_t<IsConst, const_vertex_iterator, vertex_iterator>;

        AdjacentIter() = default;
        template <bool C = IsConst, std::enable_if_t<C, int> = 0>
        AdjacentIter(const AdjacentIter<false>& other) : it_(other.it_) {}

        reference operator*() const { return it_->to_->value; }
        pointer operator->() const { return &it_->to_->value; }
        // Итератор на саму вершину (удобно для add_edge/erase_vertex).
        vertex_type vertex() const { return vertex_type(it_->to_->self); }

        AdjacentIter& operator++() { ++it_; return *this; }
        AdjacentIter operator++(int) { AdjacentIter old(*this); ++it_; return old; }
        AdjacentIter& operator--() { --it_; return *this; }
        AdjacentIter operator--(int) { AdjacentIter old(*this); --it_; return old; }

        friend bool operator==(const AdjacentIter& a, const AdjacentIter& b) { return a.it_ == b.it_; }
        friend bool operator!=(const AdjacentIter& a, const AdjacentIter& b) { return !(a == b); }

    private:
        friend class DirectedGraph;
        template <bool>
        friend class AdjacentIter;
        explicit AdjacentIter(typename EdgeList::const_iterator it) : it_(it) {}
        typename EdgeList::const_iterator it_{};
    };

    // ------------------------------------------------------------------
    // Публичные псевдонимы типов итераторов
    // ------------------------------------------------------------------
    using edge_iterator = EdgeIter<false>;
    using const_edge_iterator = EdgeIter<true>;
    using reverse_edge_iterator = std::reverse_iterator<edge_iterator>;
    using const_reverse_edge_iterator = std::reverse_iterator<const_edge_iterator>;

    using incident_edge_iterator = IncidentEdgeIter<false>;
    using const_incident_edge_iterator = IncidentEdgeIter<true>;
    using reverse_incident_edge_iterator = std::reverse_iterator<incident_edge_iterator>;
    using const_reverse_incident_edge_iterator = std::reverse_iterator<const_incident_edge_iterator>;

    using adjacent_vertex_iterator = AdjacentIter<false>;
    using const_adjacent_vertex_iterator = AdjacentIter<true>;
    using reverse_adjacent_vertex_iterator = std::reverse_iterator<adjacent_vertex_iterator>;
    using const_reverse_adjacent_vertex_iterator = std::reverse_iterator<const_adjacent_vertex_iterator>;

    // ------------------------------------------------------------------
    // Конструкторы, присваивание, деструктор
    // ------------------------------------------------------------------
    DirectedGraph() = default;

    DirectedGraph(const DirectedGraph& other) { copy_from(other); }

    DirectedGraph(DirectedGraph&& other) noexcept
        : nodes_(std::move(other.nodes_)), edge_count_(other.edge_count_) {
        other.nodes_.clear();
        other.edge_count_ = 0;
    }

    DirectedGraph& operator=(const DirectedGraph& other) {
        if (this != &other) {
            DirectedGraph copy(other);  // copy-and-swap: строгая гарантия исключений
            swap(copy);
        }
        return *this;
    }

    DirectedGraph& operator=(DirectedGraph&& other) noexcept {
        if (this != &other) {
            clear();
            swap(other);
        }
        return *this;
    }

    ~DirectedGraph() = default;

    void swap(DirectedGraph& other) noexcept {
        nodes_.swap(other.nodes_);
        std::swap(edge_count_, other.edge_count_);
    }

    // ------------------------------------------------------------------
    // Размеры, очистка
    // ------------------------------------------------------------------
    bool empty() const noexcept { return nodes_.empty(); }
    size_type vertex_count() const noexcept { return nodes_.size(); }
    size_type edge_count() const noexcept { return edge_count_; }
    void clear() noexcept {
        nodes_.clear();
        edge_count_ = 0;
    }

    // ------------------------------------------------------------------
    // Проверки присутствия
    // ------------------------------------------------------------------
    // Принадлежит ли итератор этому графу (end() вершиной не считается).
    bool has_vertex(const_vertex_iterator v) const {
        for (auto it = nodes_.cbegin(); it != nodes_.cend(); ++it) {
            if (it == v.it_) return true;
        }
        return false;
    }
    // Есть ли вершина с таким значением (нужен operator== у T).
    bool has_vertex(const T& value) const { return find_vertex(value) != vertex_cend(); }

    // Есть ли ребро from -> to. Бросает GraphError, если вершина не принадлежит графу.
    bool has_edge(const_vertex_iterator from, const_vertex_iterator to) const {
        return find_edge(from, to) != edge_cend();
    }

    // Поиск вершины по значению (первая найденная) / ребра по концам.
    const_vertex_iterator find_vertex(const T& value) const {
        return std::find(vertex_cbegin(), vertex_cend(), value);
    }
    vertex_iterator find_vertex(const T& value) {
        return std::find(vertex_begin(), vertex_end(), value);
    }
    const_edge_iterator find_edge(const_vertex_iterator from, const_vertex_iterator to) const {
        Node* a = node_of(from, "find_edge");
        Node* b = node_of(to, "find_edge");
        for (auto e = a->out.cbegin(); e != a->out.cend(); ++e) {
            if (e->to_ == b) return const_edge_iterator(&nodes_, from.it_, e);
        }
        return edge_cend();
    }
    edge_iterator find_edge(const_vertex_iterator from, const_vertex_iterator to) {
        return edge_iterator(static_cast<const DirectedGraph&>(*this).find_edge(from, to), 0);
    }

    // ------------------------------------------------------------------
    // Степени
    // ------------------------------------------------------------------
    size_type out_degree(const_vertex_iterator v) const { return node_of(v, "out_degree")->out.size(); }

    size_type in_degree(const_vertex_iterator v) const {
        const Node* target = node_of(v, "in_degree");
        size_type result = 0;
        for (const Node& n : nodes_) {
            result += static_cast<size_type>(std::count_if(
                n.out.cbegin(), n.out.cend(), [target](const Edge& e) { return e.to_ == target; }));
        }
        return result;
    }

    // Степень вершины = входящая + исходящая.
    size_type degree(const_vertex_iterator v) const { return in_degree(v) + out_degree(v); }

    // Степень ребра = число других рёбер, у которых есть общая вершина с данным.
    size_type edge_degree(const_edge_iterator e) const {
        check_edge(e, "edge_degree");
        const Edge& self = *e;
        size_type result = 0;
        for (auto it = edge_cbegin(); it != edge_cend(); ++it) {
            if (&*it == &self) continue;
            if (it->from_ == self.from_ || it->from_ == self.to_ || it->to_ == self.from_ || it->to_ == self.to_) {
                ++result;
            }
        }
        return result;
    }

    // ------------------------------------------------------------------
    // Добавление
    // ------------------------------------------------------------------
    vertex_iterator add_vertex(const T& value) {
        nodes_.emplace_back(value);
        return finish_add_vertex();
    }
    vertex_iterator add_vertex(T&& value) {
        nodes_.emplace_back(std::move(value));
        return finish_add_vertex();
    }

    // Добавляет ребро from -> to (петли допускаются, кратные рёбра - нет).
    edge_iterator add_edge(const_vertex_iterator from, const_vertex_iterator to) {
        Node* a = node_of(from, "add_edge");
        Node* b = node_of(to, "add_edge");
        for (const Edge& e : a->out) {
            if (e.to_ == b) throw GraphError("add_edge: такое ребро уже существует");
        }
        a->out.push_back(Edge(a, b));
        ++edge_count_;
        return edge_iterator(const_edge_iterator(&nodes_, from.it_, std::prev(a->out.cend())), 0);
    }

    // ------------------------------------------------------------------
    // Удаление
    // ------------------------------------------------------------------
    // Удаляет вершину вместе со всеми инцидентными рёбрами.
    // Возвращает итератор на следующую вершину.
    vertex_iterator erase_vertex(const_vertex_iterator v) {
        Node* victim = node_of(v, "erase_vertex");
        for (Node& n : nodes_) {
            const size_type before = n.out.size();
            n.out.remove_if([victim](const Edge& e) { return e.to_ == victim; });
            edge_count_ -= before - n.out.size();
        }
        edge_count_ -= victim->out.size();  // оставшиеся исходящие рёбра самой вершины
        return vertex_iterator(nodes_.erase(v.it_));
    }

    // Удаляет ребро по итератору, возвращает итератор на следующее ребро.
    edge_iterator erase_edge(const_edge_iterator e) {
        check_edge(e, "erase_edge");
        Node* owner = e.edge_->from_;
        auto next = owner->out.erase(e.edge_);
        --edge_count_;
        const_edge_iterator result(&nodes_, e.node_, next);
        result.skip_empty_forward();
        return edge_iterator(result, 0);
    }

    // Удаляет ребро from -> to; бросает GraphError, если такого ребра нет.
    void erase_edge(const_vertex_iterator from, const_vertex_iterator to) {
        const_edge_iterator e = find_edge(from, to);
        if (e == edge_cend()) throw GraphError("erase_edge: такого ребра нет");
        erase_edge(e);
    }

    // ------------------------------------------------------------------
    // Итераторы вершин
    // ------------------------------------------------------------------
    vertex_iterator vertex_begin() { return vertex_iterator(nodes_.begin()); }
    vertex_iterator vertex_end() { return vertex_iterator(nodes_.end()); }
    const_vertex_iterator vertex_begin() const { return const_vertex_iterator(nodes_.cbegin()); }
    const_vertex_iterator vertex_end() const { return const_vertex_iterator(nodes_.cend()); }
    const_vertex_iterator vertex_cbegin() const { return vertex_begin(); }
    const_vertex_iterator vertex_cend() const { return vertex_end(); }
    reverse_vertex_iterator vertex_rbegin() { return reverse_vertex_iterator(vertex_end()); }
    reverse_vertex_iterator vertex_rend() { return reverse_vertex_iterator(vertex_begin()); }
    const_reverse_vertex_iterator vertex_rbegin() const { return const_reverse_vertex_iterator(vertex_end()); }
    const_reverse_vertex_iterator vertex_rend() const { return const_reverse_vertex_iterator(vertex_begin()); }
    const_reverse_vertex_iterator vertex_crbegin() const { return vertex_rbegin(); }
    const_reverse_vertex_iterator vertex_crend() const { return vertex_rend(); }

    // ------------------------------------------------------------------
    // Итераторы рёбер
    // ------------------------------------------------------------------
    edge_iterator edge_begin() { return edge_iterator(make_edge_begin(), 0); }
    edge_iterator edge_end() { return edge_iterator(make_edge_end(), 0); }
    const_edge_iterator edge_begin() const { return make_edge_begin(); }
    const_edge_iterator edge_end() const { return make_edge_end(); }
    const_edge_iterator edge_cbegin() const { return make_edge_begin(); }
    const_edge_iterator edge_cend() const { return make_edge_end(); }
    reverse_edge_iterator edge_rbegin() { return reverse_edge_iterator(edge_end()); }
    reverse_edge_iterator edge_rend() { return reverse_edge_iterator(edge_begin()); }
    const_reverse_edge_iterator edge_rbegin() const { return const_reverse_edge_iterator(edge_end()); }
    const_reverse_edge_iterator edge_rend() const { return const_reverse_edge_iterator(edge_begin()); }
    const_reverse_edge_iterator edge_crbegin() const { return edge_rbegin(); }
    const_reverse_edge_iterator edge_crend() const { return edge_rend(); }

    // ------------------------------------------------------------------
    // Итераторы рёбер, инцидентных вершине
    // ------------------------------------------------------------------
    incident_edge_iterator incident_edge_begin(const_vertex_iterator v) {
        return incident_edge_iterator(make_incident_begin(v, "incident_edge_begin"), 0);
    }
    incident_edge_iterator incident_edge_end(const_vertex_iterator v) {
        return incident_edge_iterator(make_incident_end(v, "incident_edge_end"), 0);
    }
    const_incident_edge_iterator incident_edge_begin(const_vertex_iterator v) const {
        return make_incident_begin(v, "incident_edge_begin");
    }
    const_incident_edge_iterator incident_edge_end(const_vertex_iterator v) const {
        return make_incident_end(v, "incident_edge_end");
    }
    const_incident_edge_iterator incident_edge_cbegin(const_vertex_iterator v) const { return incident_edge_begin(v); }
    const_incident_edge_iterator incident_edge_cend(const_vertex_iterator v) const { return incident_edge_end(v); }
    reverse_incident_edge_iterator incident_edge_rbegin(const_vertex_iterator v) {
        return reverse_incident_edge_iterator(incident_edge_end(v));
    }
    reverse_incident_edge_iterator incident_edge_rend(const_vertex_iterator v) {
        return reverse_incident_edge_iterator(incident_edge_begin(v));
    }
    const_reverse_incident_edge_iterator incident_edge_rbegin(const_vertex_iterator v) const {
        return const_reverse_incident_edge_iterator(incident_edge_end(v));
    }
    const_reverse_incident_edge_iterator incident_edge_rend(const_vertex_iterator v) const {
        return const_reverse_incident_edge_iterator(incident_edge_begin(v));
    }
    const_reverse_incident_edge_iterator incident_edge_crbegin(const_vertex_iterator v) const {
        return incident_edge_rbegin(v);
    }
    const_reverse_incident_edge_iterator incident_edge_crend(const_vertex_iterator v) const {
        return incident_edge_rend(v);
    }

    // ------------------------------------------------------------------
    // Итераторы смежных вершин
    // ------------------------------------------------------------------
    adjacent_vertex_iterator adjacent_vertex_begin(const_vertex_iterator v) {
        return adjacent_vertex_iterator(node_of(v, "adjacent_vertex_begin")->out.cbegin());
    }
    adjacent_vertex_iterator adjacent_vertex_end(const_vertex_iterator v) {
        return adjacent_vertex_iterator(node_of(v, "adjacent_vertex_end")->out.cend());
    }
    const_adjacent_vertex_iterator adjacent_vertex_begin(const_vertex_iterator v) const {
        return const_adjacent_vertex_iterator(node_of(v, "adjacent_vertex_begin")->out.cbegin());
    }
    const_adjacent_vertex_iterator adjacent_vertex_end(const_vertex_iterator v) const {
        return const_adjacent_vertex_iterator(node_of(v, "adjacent_vertex_end")->out.cend());
    }
    const_adjacent_vertex_iterator adjacent_vertex_cbegin(const_vertex_iterator v) const {
        return adjacent_vertex_begin(v);
    }
    const_adjacent_vertex_iterator adjacent_vertex_cend(const_vertex_iterator v) const { return adjacent_vertex_end(v); }
    reverse_adjacent_vertex_iterator adjacent_vertex_rbegin(const_vertex_iterator v) {
        return reverse_adjacent_vertex_iterator(adjacent_vertex_end(v));
    }
    reverse_adjacent_vertex_iterator adjacent_vertex_rend(const_vertex_iterator v) {
        return reverse_adjacent_vertex_iterator(adjacent_vertex_begin(v));
    }
    const_reverse_adjacent_vertex_iterator adjacent_vertex_rbegin(const_vertex_iterator v) const {
        return const_reverse_adjacent_vertex_iterator(adjacent_vertex_end(v));
    }
    const_reverse_adjacent_vertex_iterator adjacent_vertex_rend(const_vertex_iterator v) const {
        return const_reverse_adjacent_vertex_iterator(adjacent_vertex_begin(v));
    }
    const_reverse_adjacent_vertex_iterator adjacent_vertex_crbegin(const_vertex_iterator v) const {
        return adjacent_vertex_rbegin(v);
    }
    const_reverse_adjacent_vertex_iterator adjacent_vertex_crend(const_vertex_iterator v) const {
        return adjacent_vertex_rend(v);
    }

    // ------------------------------------------------------------------
    // Сравнение. Графы равны, если совпадают последовательности значений
    // вершин (в порядке обхода) и множества рёбер (по номерам вершин).
    // Порядок - лексикографический: сначала вершины, затем рёбра.
    // Нужны operator== и operator< у T.
    // ------------------------------------------------------------------
    friend bool operator==(const DirectedGraph& a, const DirectedGraph& b) {
        if (a.vertex_count() != b.vertex_count() || a.edge_count() != b.edge_count()) return false;
        if (!std::equal(a.vertex_cbegin(), a.vertex_cend(), b.vertex_cbegin())) return false;
        return a.sorted_edge_indices() == b.sorted_edge_indices();
    }
    friend bool operator!=(const DirectedGraph& a, const DirectedGraph& b) { return !(a == b); }
    friend bool operator<(const DirectedGraph& a, const DirectedGraph& b) {
        if (std::lexicographical_compare(a.vertex_cbegin(), a.vertex_cend(), b.vertex_cbegin(), b.vertex_cend())) {
            return true;
        }
        if (std::lexicographical_compare(b.vertex_cbegin(), b.vertex_cend(), a.vertex_cbegin(), a.vertex_cend())) {
            return false;
        }
        return a.sorted_edge_indices() < b.sorted_edge_indices();
    }
    friend bool operator>(const DirectedGraph& a, const DirectedGraph& b) { return b < a; }
    friend bool operator<=(const DirectedGraph& a, const DirectedGraph& b) { return !(b < a); }
    friend bool operator>=(const DirectedGraph& a, const DirectedGraph& b) { return !(a < b); }

    // ------------------------------------------------------------------
    // Текстовое представление (нужен operator<< у T):
    //   DirectedGraph: 3 vertices, 2 edges
    //   vertices: 0:a, 1:b, 2:c
    //   edges: 0->1, 1->2
    // Построено на итераторах и std::for_each.
    // ------------------------------------------------------------------
    friend std::ostream& operator<<(std::ostream& os, const DirectedGraph& g) {
        const auto index = g.index_map();
        os << "DirectedGraph: " << g.vertex_count() << " vertices, " << g.edge_count() << " edges\n";
        os << "vertices:";
        size_type i = 0;
        std::for_each(g.vertex_cbegin(), g.vertex_cend(), [&](const T& value) {
            os << (i == 0 ? " " : ", ") << i << ':' << value;
            ++i;
        });
        os << "\nedges:";
        bool first = true;
        std::for_each(g.edge_cbegin(), g.edge_cend(), [&](const Edge& e) {
            os << (first ? " " : ", ") << index.at(e.from_) << "->" << index.at(e.to_);
            first = false;
        });
        return os;
    }

private:
    // ---- служебные функции -------------------------------------------
    void copy_from(const DirectedGraph& other) {
        std::unordered_map<const Node*, Node*> mapping;
        for (const Node& n : other.nodes_) {
            nodes_.emplace_back(n.value);
            Node& copy = nodes_.back();
            copy.self = std::prev(nodes_.end());
            mapping[&n] = &copy;
        }
        for (const Node& n : other.nodes_) {
            Node* from = mapping.at(&n);
            for (const Edge& e : n.out) {
                from->out.push_back(Edge(from, mapping.at(e.to_)));
            }
        }
        edge_count_ = other.edge_count_;
    }

    vertex_iterator finish_add_vertex() {
        auto it = std::prev(nodes_.end());
        it->self = it;
        return vertex_iterator(it);
    }

    // Проверяет принадлежность итератора графу и возвращает узел.
    Node* node_of(const_vertex_iterator v, const char* where) const {
        if (!has_vertex(v)) {
            throw GraphError(std::string(where) + ": итератор не указывает на вершину этого графа");
        }
        return &*v.it_->self;
    }

    void check_edge(const_edge_iterator e, const char* where) const {
        if (e.nodes_ != &nodes_ || e.is_end()) {
            throw GraphError(std::string(where) + ": итератор не указывает на ребро этого графа");
        }
    }

    const_edge_iterator make_edge_begin() const {
        const_edge_iterator it(&nodes_, nodes_.cbegin(),
                               nodes_.empty() ? typename EdgeList::const_iterator() : nodes_.cbegin()->out.cbegin());
        it.skip_empty_forward();
        return it;
    }
    const_edge_iterator make_edge_end() const {
        return const_edge_iterator(&nodes_, nodes_.cend(), typename EdgeList::const_iterator());
    }

    const_incident_edge_iterator make_incident_begin(const_vertex_iterator v, const char* where) const {
        const Node* node = node_of(v, where);
        const_incident_edge_iterator it(make_edge_begin(), make_edge_end(), node);
        it.settle();
        return it;
    }
    const_incident_edge_iterator make_incident_end(const_vertex_iterator v, const char* where) const {
        const Node* node = node_of(v, where);
        return const_incident_edge_iterator(make_edge_end(), make_edge_end(), node);
    }

    std::unordered_map<const Node*, size_type> index_map() const {
        std::unordered_map<const Node*, size_type> result;
        size_type i = 0;
        for (const Node& n : nodes_) result[&n] = i++;
        return result;
    }

    std::vector<std::pair<size_type, size_type>> sorted_edge_indices() const {
        const auto index = index_map();
        std::vector<std::pair<size_type, size_type>> result;
        result.reserve(edge_count_);
        std::for_each(edge_cbegin(), edge_cend(), [&](const Edge& e) {
            result.emplace_back(index.at(e.from_), index.at(e.to_));
        });
        std::sort(result.begin(), result.end());
        return result;
    }

    NodeList nodes_;
    size_type edge_count_ = 0;
};

}  // namespace lab4

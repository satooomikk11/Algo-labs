#include <iostream>
#include <vector>

class Graph {
private:
    int vertexCount;
    std::vector<std::vector<int>> adjacencyList;

public:
    explicit Graph(int n) : vertexCount(n), adjacencyList(n) {}

    void addEdge(int from, int to) {
        adjacencyList[from].push_back(to);
    }

    int getVertexCount() const {
        return vertexCount;
    }

    const std::vector<int>& getAdjacentVertices(int vertex) const {
        return adjacencyList[vertex];
    }
};

Graph reverseGraph(const Graph& graph) {
    Graph reversed(graph.getVertexCount());

    for (int v = 0; v < graph.getVertexCount(); ++v) {
        for (int to : graph.getAdjacentVertices(v)) {
            reversed.addEdge(to, v);
        }
    }

    return reversed;
}

class OrderVisitor {
private:
    std::vector<int>& order;

public:
    explicit OrderVisitor(std::vector<int>& order) : order(order) {}

    void discoverVertex(int) {}

    void finishVertex(int v) {
        order.push_back(v);
    }
};

class ComponentVisitor {
private:
    std::vector<int>& component;
    int componentCount;

public:
    ComponentVisitor(std::vector<int>& component, int componentCount) : component(component), componentCount(componentCount) {}

    void discoverVertex(int v) {
        component[v] = componentCount;
    }

    void finishVertex(int) {}
};

template <typename Visitor>
void dfs(const Graph& graph, int start, std::vector<bool>& used, std::vector<int>& nextEdge, Visitor& visitor) {
    std::vector<int> stack;
    stack.push_back(start);
    used[start] = true;
    visitor.discoverVertex(start);

    while (!stack.empty()) {
        int v = stack.back();

        const auto& adjacent = graph.getAdjacentVertices(v);

        if (nextEdge[v] == static_cast<int>(adjacent.size())) {
            visitor.finishVertex(v);
            stack.pop_back();
            continue;
        }

        int to = adjacent[nextEdge[v]++];

        if (!used[to]) {
            used[to] = true;
            visitor.discoverVertex(to);
            stack.push_back(to);
        }
    }
}

std::vector<int> buildOrder(const Graph& graph) {
    int n = graph.getVertexCount();

    std::vector<bool> used(n, false);
    std::vector<int> nextEdge(n, 0);
    std::vector<int> order;
    order.reserve(n);

    OrderVisitor visitor(order);

    for (int start = 0; start < n; ++start) {
        if (used[start]) {
            continue;
        }

        dfs(graph, start, used, nextEdge, visitor);
    }

    return order;
}

struct SccResult {
    int componentCount;
    std::vector<int> component;
};

SccResult findComponents(const Graph& graph) {
    int n = graph.getVertexCount();

    std::vector<int> order = buildOrder(graph);
    Graph reversed = reverseGraph(graph);

    std::vector<bool> used(n, false);
    std::vector<int> nextEdge(n, 0);
    std::vector<int> component(n, -1);
    int componentCount = 0;

    for (int i = static_cast<int>(order.size()) - 1; i >= 0; --i) {
        int start = order[i];

        if (used[start]) {
            continue;
        }

        ComponentVisitor visitor(component, componentCount);
        dfs(reversed, start, used, nextEdge, visitor);

        ++componentCount;
    }

    return {componentCount, component};
}

Graph readGraph() {
    int n = 0, m = 0;
    std::cin >> n >> m;

    Graph graph(n);

    for (int i = 0; i < m; ++i) {
        int from, to;
        std::cin >> from >> to;

        graph.addEdge(from - 1, to - 1);
    }

    return graph;
}

void printResult(const SccResult& result) {
    std::cout << result.componentCount << '\n';

    const auto& component = result.component;

    for (int v = 0; v < static_cast<int>(component.size()); ++v) {
        if (v > 0) {
            std::cout << ' ';
        }

        std::cout << component[v] + 1;
    }
    std::cout << '\n';
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    Graph graph = readGraph();

    SccResult result = findComponents(graph);

    printResult(result);

    return 0;
}

#include <iostream>
#include <vector>

class Graph {
private:
    int vertexCount;
    std::vector<std::vector<int>> adjacencyList;
    std::vector<std::vector<int>> reversedAdjacencyList;

public:
    Graph(int n) : vertexCount(n), adjacencyList(n + 1), reversedAdjacencyList(n + 1) {}

    void addEdge(int from, int to) {
        adjacencyList[from].push_back(to);
        reversedAdjacencyList[to].push_back(from);
    }

    int getVertexCount() const {
        return vertexCount;
    }

    const std::vector<int>& getAdjacentVertices(int vertex) const {
        return adjacencyList[vertex];
    }

    const std::vector<int>& getReversedAdjacentVertices(int vertex) const {
        return reversedAdjacencyList[vertex];
    }
};

class StronglyConnectedComponents {
private:
    const Graph& graph;
    std::vector<bool> used;
    std::vector<int> nextEdge;
    std::vector<int> order;
    std::vector<int> component;
    int componentCount;

    void firstDfs(int start) {
        std::vector<int> stack;
        stack.push_back(start);
        used[start] = true;

        while (!stack.empty()) {
            int v = stack.back();

            const auto& adjacent = graph.getAdjacentVertices(v);

            if (nextEdge[v] == static_cast<int>(adjacent.size())) {
                order.push_back(v);
                stack.pop_back();
                continue;
            }

            int to = adjacent[nextEdge[v]++];

            if (!used[to]) {
                used[to] = true;
                stack.push_back(to);
            }
        }
    }

    void buildOrder() {
        int n = graph.getVertexCount();

        for (int start = 1; start <= n; ++start) {
            if (!used[start]) {
                firstDfs(start);
            }
        }
    }

    void secondDfs(int start) {
        std::vector<int> stack;
        stack.push_back(start);
        component[start] = componentCount;

        while (!stack.empty()) {
            int v = stack.back();
            stack.pop_back();

            const auto& adjacent = graph.getReversedAdjacentVertices(v);

            for (int to : adjacent) {
                if (component[to] == 0) {
                    component[to] = componentCount;
                    stack.push_back(to);
                }
            }
        }
    }

public:
    explicit StronglyConnectedComponents(const Graph& graph)
        : graph(graph),
          used(graph.getVertexCount() + 1, false),
          nextEdge(graph.getVertexCount() + 1, 0),
          component(graph.getVertexCount() + 1, 0),
          componentCount(0) {
        order.reserve(graph.getVertexCount());
    }

    void findComponents() {
        buildOrder();

        for (int i = static_cast<int>(order.size()) - 1; i >= 0; --i) {
            int start = order[i];

            if (component[start] != 0) {
                continue;
            }

            ++componentCount;
            secondDfs(start);
        }
    }

    int getComponentCount() const {
        return componentCount;
    }

    const std::vector<int>& getComponents() const {
        return component;
    }
};

Graph readGraph(int& N, int& M) {
    std::cin >> N >> M;

    Graph graph(N);

    for (int i = 0; i < M; ++i) {
        int from, to;
        std::cin >> from >> to;

        graph.addEdge(from, to);
    }

    return graph;
}

void printResult(const StronglyConnectedComponents& scc, int N) {
    std::cout << scc.getComponentCount() << '\n';

    const auto& component = scc.getComponents();

    for (int v = 1; v <= N; ++v) {
        if (v > 1) {
            std::cout << ' ';
        }
        std::cout << component[v];
    }
    std::cout << '\n';
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int N, M;
    Graph graph = readGraph(N, M);

    StronglyConnectedComponents scc(graph);
    scc.findComponents();

    printResult(scc, N);

    return 0;
}

#include <algorithm>
#include <iostream>
#include <limits>
#include <queue>
#include <string>
#include <vector>

struct Edge {
    int to;
    int capacity;
};

class FlowNetwork {
public:
    explicit FlowNetwork(int n)
        : graph_(n), level_(n, -1), next_(n, 0) {
    }

    int AddEdge(int from, int to, int capacity) {
        int id = static_cast<int>(edges_.size());

        graph_[from].push_back(id);
        edges_.push_back({to, capacity});

        graph_[to].push_back(id + 1);
        edges_.push_back({from, 0});

        return id;
    }

    void FindMaxFlow(int source, int sink) {
        while (Bfs(source, sink)) {
            std::fill(next_.begin(), next_.end(), 0);

            while (Dfs(source, sink, std::numeric_limits<int>::max()) > 0) {
            }
        }
    }

    int GetEdgeFlow(int id) const {
        return edges_[id ^ 1].capacity;
    }

private:
    bool Bfs(int source, int sink) {
        std::fill(level_.begin(), level_.end(), -1);

        std::queue<int> queue;
        queue.push(source);
        level_[source] = 0;

        while (!queue.empty()) {
            int v = queue.front();
            queue.pop();

            for (int id : graph_[v]) {
                int to = edges_[id].to;

                if (level_[to] == -1 && edges_[id].capacity > 0) {
                    level_[to] = level_[v] + 1;
                    queue.push(to);
                }
            }
        }

        return level_[sink] != -1;
    }

    int Dfs(int v, int sink, int flow) {
        if (v == sink) {
            return flow;
        }

        for (int& i = next_[v];
             i < static_cast<int>(graph_[v].size()); ++i) {
            int id = graph_[v][i];
            Edge& edge = edges_[id];

            if (edge.capacity == 0 ||
                level_[edge.to] != level_[v] + 1) {
                continue;
            }

            int pushed = Dfs(edge.to, sink,
                std::min(flow, edge.capacity));

            if (pushed > 0) {
                edge.capacity -= pushed;
                edges_[id ^ 1].capacity += pushed;

                return pushed;
            }
        }

        return 0;
    }

    std::vector<std::vector<int>> graph_;
    std::vector<Edge> edges_;
    std::vector<int> level_;
    std::vector<int> next_;
};

void RestoreField(std::vector<std::string>& field) {
    int n = static_cast<int>(field.size());
    int m = static_cast<int>(field[0].size());

    std::vector<int> rowCount(n, 0);
    std::vector<int> columnCount(m, 0);
    std::vector<int> rowPlus(n, 0);
    std::vector<int> columnPlus(m, 0);

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            if (field[i][j] != 'X') {
                ++rowCount[i];
                ++columnCount[j];
            }

            if (field[i][j] == '+') {
                ++rowPlus[i];
                ++columnPlus[j];
            }
        }
    }

    int source = n + m;
    int sink = source + 1;

    FlowNetwork network(n + m + 2);

    std::vector<std::vector<int>> edgeId(
        n, std::vector<int>(m, -1));

    for (int i = 0; i < n; ++i) {
        network.AddEdge(source, i,
            rowCount[i] / 2 - rowPlus[i]);
    }

    for (int j = 0; j < m; ++j) {
        network.AddEdge(n + j, sink,
            columnCount[j] / 2 - columnPlus[j]);
    }

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            if (field[i][j] == '?') {
                edgeId[i][j] = network.AddEdge(i, n + j, 1);
            }
        }
    }

    network.FindMaxFlow(source, sink);

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            if (field[i][j] == '?') {
                if (network.GetEdgeFlow(edgeId[i][j]) == 1) {
                    field[i][j] = '+';
                } else {
                    field[i][j] = '-';
                }
            }
        }
    }
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    int m = 0;
    std::cin >> n >> m;

    std::vector<std::string> field(n);

    for (int i = 0; i < n; ++i) {
        std::cin >> field[i];
    }

    RestoreField(field);

    for (int i = 0; i < n; ++i) {
        std::cout << field[i] << '\n';
    }

    return 0;
}

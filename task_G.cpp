#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <queue>
#include <string>
#include <unordered_map>
#include <vector>

const int BOARD_SIDE = 4;
const int BOARD_SIZE = BOARD_SIDE * BOARD_SIDE;
const int MAX_NEIGHBORS = 4;
const int BITS_PER_CELL = 4;
const std::uint64_t CELL_MASK = (1ULL << BITS_PER_CELL) - 1;
const int EMPTY_TILE = 0;
const int GOAL_ZERO = BOARD_SIZE - 1;

const int PATTERN_SIZE = 5;
const int PATTERN_COUNT = 3;
const std::uint32_t PATTERN_STATE_COUNT = 1u << (BITS_PER_CELL * (PATTERN_SIZE + 1));
const unsigned char UNKNOWN_DISTANCE = 255;

const int NO_PARENT = -1;
const int INITIAL_CAPACITY = 100000;

int getCell(std::uint64_t state, int pos) {
    return static_cast<int>((state >> (BITS_PER_CELL * pos)) & CELL_MASK);
}

std::uint64_t setCell(std::uint64_t state, int pos, int value) {
    int shift = BITS_PER_CELL * pos;
    state &= ~(CELL_MASK << shift);
    state |= static_cast<std::uint64_t>(value) << shift;
    return state;
}

std::uint64_t makeGoalBoard() {
    std::uint64_t board = 0;
    for (int i = 0; i < GOAL_ZERO; ++i) {
        board = setCell(board, i, i + 1);
    }
    return board;
}

const std::uint64_t GOAL_BOARD = makeGoalBoard();

std::uint64_t moveZero(std::uint64_t board, int zero, int nextZero) {
    int tile = getCell(board, nextZero);
    board = setCell(board, zero, tile);
    return setCell(board, nextZero, EMPTY_TILE);
}

int transpose(int pos) {
    return (pos % BOARD_SIDE) * BOARD_SIDE + pos / BOARD_SIDE;
}

std::uint64_t readBoard(int& zero) {
    std::uint64_t board = 0;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        int tile = 0;
        std::cin >> tile;
        board = setCell(board, i, tile);

        if (tile == EMPTY_TILE) {
            zero = i;
        }
    }

    return board;
}

bool isSolvable(std::uint64_t board, int zero) {
    int inversions = 0;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        int tile = getCell(board, i);
        for (int j = 0; j < i; ++j) {
            int prevTile = getCell(board, j);
            if (tile != EMPTY_TILE && prevTile != EMPTY_TILE &&
                prevTile > tile) {
                ++inversions;
            }
        }
    }

    return (inversions + zero / BOARD_SIDE) % 2 != 0;
}

struct BoardNeighbors {
    std::array<std::array<int, MAX_NEIGHBORS>, BOARD_SIZE> neighbors{};
    std::array<std::array<char, MAX_NEIGHBORS>, BOARD_SIZE> moves{};
    std::array<int, BOARD_SIZE> degree{};

    void buildNeighbors() {
        for (int i = 0; i < BOARD_SIZE; ++i) {
            if (i >= BOARD_SIDE) {
                neighbors[i][degree[i]] = i - BOARD_SIDE;
                moves[i][degree[i]++] = 'D';
            }
            if (i < BOARD_SIZE - BOARD_SIDE) {
                neighbors[i][degree[i]] = i + BOARD_SIDE;
                moves[i][degree[i]++] = 'U';
            }
            if (i % BOARD_SIDE > 0) {
                neighbors[i][degree[i]] = i - 1;
                moves[i][degree[i]++] = 'R';
            }
            if (i % BOARD_SIDE < BOARD_SIDE - 1) {
                neighbors[i][degree[i]] = i + 1;
                moves[i][degree[i]++] = 'L';
            }
        }
    }
};

class PatternDatabase {
public:
    void buildPatterns(const BoardNeighbors& boardNeighbors) {
        for (int group = 0; group < PATTERN_COUNT; ++group) {
            patterns_[group].assign(PATTERN_STATE_COUNT, UNKNOWN_DISTANCE);
            std::uint32_t target = makePatternGoal(group);

            std::deque<std::uint32_t> queue;
            queue.push_back(target);
            patterns_[group][target] = 0;

            while (!queue.empty()) {
                std::uint32_t current = queue.front();
                queue.pop_front();
                int zero = getCell(current, 0);
                int distance = patterns_[group][current];

                for (int i = 0; i < boardNeighbors.degree[zero]; ++i) {
                    int nextZero = boardNeighbors.neighbors[zero][i];
                    std::uint32_t next = setPatternPosition(current, 0, nextZero);
                    int cost = 0;

                    for (int j = 1; j <= PATTERN_SIZE; ++j) {
                        if (getCell(current, j) == nextZero) {
                            next = setPatternPosition(next, j, zero);
                            cost = 1;
                            break;
                        }
                    }

                    int nextDistance = distance + cost;
                    if (nextDistance < patterns_[group][next]) {
                        patterns_[group][next] =
                            static_cast<unsigned char>(nextDistance);
                        if (cost == 0) {
                            queue.push_front(next);
                        } else {
                            queue.push_back(next);
                        }
                    }
                }
            }
        }
    }

    int ManhattanHeuristic(std::uint64_t board, int zero) const {
        std::array<std::uint32_t, PATTERN_COUNT> state{};
        std::array<std::uint32_t, PATTERN_COUNT> transposedState{};
        int manhattan = 0;

        for (int group = 0; group < PATTERN_COUNT; ++group) {
            state[group] = setPatternPosition(state[group], 0, zero);
            transposedState[group] = setPatternPosition(transposedState[group], 0, transpose(zero));
        }

        for (int pos = 0; pos < BOARD_SIZE; ++pos) {
            int tile = getCell(board, pos);
            if (tile == EMPTY_TILE) {
                continue;
            }

            int target = tile - 1;
            manhattan += std::abs(pos / BOARD_SIDE - target / BOARD_SIDE) +
                         std::abs(pos % BOARD_SIDE - target % BOARD_SIDE);

            int group = target / PATTERN_SIZE;
            int index = target % PATTERN_SIZE + 1;
            state[group] = setPatternPosition(state[group], index, pos);

            int mapped = transpose(target);
            int transposedGroup = mapped / PATTERN_SIZE;
            int transposedIndex = mapped % PATTERN_SIZE + 1;
            transposedState[transposedGroup] = setPatternPosition(
                transposedState[transposedGroup], transposedIndex, transpose(pos)
            );
        }

        int h = 0;
        int transposedH = 0;
        for (int group = 0; group < PATTERN_COUNT; ++group) {
            h += patterns_[group][state[group]];
            transposedH += patterns_[group][transposedState[group]];
        }
        return std::max({h, transposedH, manhattan});
    }

private:
    static std::uint32_t setPatternPosition(std::uint32_t state, int index, int pos) {
        return static_cast<std::uint32_t>(setCell(state, index, pos));
    }

    static std::uint32_t makePatternGoal(int group) {
        std::uint32_t target = setPatternPosition(0, 0, GOAL_ZERO);
        for (int i = 0; i < PATTERN_SIZE; ++i) {
            int tile = group * PATTERN_SIZE + i + 1;
            target = setPatternPosition(target, i + 1, tile - 1);
        }
        return target;
    }

    std::array<std::vector<unsigned char>, PATTERN_COUNT> patterns_;
};

struct Node {
    std::uint64_t board;
    int parent;
    int g;
    int h;
    int zero;
    char move;
};

struct QueueItem {
    int f;
    int h;
    int g;
    int id;
};

struct Compare {
    bool operator()(const QueueItem& a, const QueueItem& b) const {
        if (a.f != b.f) {
            return a.f > b.f;
        }
        return a.h > b.h;
    }
};

struct Solver {
    static std::string restore(const std::vector<Node>& nodes, int id) {
        std::string answer;
        while (nodes[id].parent != NO_PARENT) {
            answer.push_back(nodes[id].move);
            id = nodes[id].parent;
        }
        std::reverse(answer.begin(), answer.end());
        return answer;
    }

    std::string solve(std::uint64_t start, int startZero, const BoardNeighbors& boardNeighbors, const PatternDatabase& patternDatabase) const {
        std::vector<Node> nodes;
        nodes.reserve(INITIAL_CAPACITY);
        std::unordered_map<std::uint64_t, int> best;
        best.reserve(INITIAL_CAPACITY);
        std::priority_queue<QueueItem, std::vector<QueueItem>, Compare> queue;

        int startH = patternDatabase.ManhattanHeuristic(start, startZero);
        nodes.push_back({start, NO_PARENT, 0, startH, startZero, ' '});
        best[start] = 0;
        queue.push({startH, startH, 0, 0});

        while (!queue.empty()) {
            QueueItem item = queue.top();
            queue.pop();
            Node current = nodes[item.id];
            if (item.g != current.g) {
                continue;
            }
            if (current.board == GOAL_BOARD) {
                return restore(nodes, item.id);
            }

            for (int i = 0; i < boardNeighbors.degree[current.zero]; ++i) {
                int nextZero = boardNeighbors.neighbors[current.zero][i];
                int nextG = current.g + 1;
                std::uint64_t nextBoard = moveZero(current.board, current.zero, nextZero);

                auto it = best.find(nextBoard);
                int nextId;
                int nextH;

                if (it != best.end()) {
                    nextId = it->second;

                    if (nextG >= nodes[nextId].g) {
                        continue;
                    }
                    nodes[nextId].g = nextG;
                    nodes[nextId].parent = item.id;
                    nodes[nextId].move = boardNeighbors.moves[current.zero][i];
                    nextH = nodes[nextId].h;
                } else {
                    nextH = patternDatabase.ManhattanHeuristic(nextBoard, nextZero);
                    nextId = static_cast<int>(nodes.size());
                    nodes.push_back({nextBoard, item.id, nextG, nextH, nextZero, boardNeighbors.moves[current.zero][i]});
                    best[nextBoard] = nextId;
                }
                queue.push({nextG + nextH, nextH, nextG, nextId});
            }
        }
        return "";
    }
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int zero = 0;
    std::uint64_t start = readBoard(zero);

    if (!isSolvable(start, zero)) {
        std::cout << -1 << '\n';
        return 0;
    }

    if (start == GOAL_BOARD) {
        std::cout << 0 << '\n' << '\n';
        return 0;
    }

    BoardNeighbors boardNeighbors;
    boardNeighbors.buildNeighbors();

    PatternDatabase patternDatabase;
    patternDatabase.buildPatterns(boardNeighbors);

    Solver solver;
    std::string answer = solver.solve(start, zero, boardNeighbors, patternDatabase);
    if (answer.empty()) {
        std::cout << -1 << '\n';
    } else {
        std::cout << answer.size() << '\n';
        std::cout << answer << '\n';
    }
    return 0;
}

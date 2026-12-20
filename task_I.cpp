#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

class Matrix {
public:
    explicit Matrix(int size)
        : data_(size, std::vector<int>(size, 0)) {}

    int size() const {
        return static_cast<int>(data_.size());
    }

    std::vector<int>& operator[](int row) {
        return data_[row];
    }

    const std::vector<int>& operator[](int row) const {
        return data_[row];
    }

private:
    std::vector<std::vector<int>> data_;
};

Matrix mul(const Matrix& left, const Matrix& right, int mod) {
    int matrix_size = left.size();
    Matrix result(matrix_size);

    for (int row = 0; row < matrix_size; ++row) {
        for (int column = 0; column < matrix_size; ++column) {
            long long sum = 0;
            for (int i = 0; i < matrix_size; ++i) {
                sum += static_cast<long long>(
                    left[row][i] * right[i][column]
                );
            }
            result[row][column] = sum % mod;
        }
    }

    return result;
}

std::string subtract_one(std::string s) {
    int i = s.length() - 1;
    while (i >= 0 && s[i] == '0') {
        s[i] = '9';
        --i;
    }
    if (i >= 0) s[i]--;
    int pos = s.find_first_not_of('0');
    if (pos == std::string::npos) return "0";
    return s.substr(pos);
}

std::vector<int> to_binary(std::string s) {
    std::vector<int> bits;
    if (s == "0") return bits;
    while (s != "0") {
        int rem = 0;
        for (int i = 0; i < (int)s.length(); ++i) {
            int digit = (s[i] - '0') + rem * 10;
            s[i] = (digit / 2) + '0';
            rem = digit % 2;
        }
        bits.push_back(rem);
        int pos = s.find_first_not_of('0');
        if (pos == std::string::npos) s = "0";
        else s = s.substr(pos);
    }
    return bits;
}

void count_valid_territory_distributions() {
    std::string n_str;
    int m = 0, mod = 0;
    std::cin >> n_str >> m >> mod;

    if (n_str == "1") {
        int ans = (1 << m) % mod;
        std::cout << ans << '\n';
        return;
    }

    int state_count = 1 << m;

    Matrix transition_matrix(state_count);
    for (int upper_mask = 0; upper_mask < state_count; ++upper_mask) {
        for (int lower_mask = 0; lower_mask < state_count; ++lower_mask) {
            bool ok = true;
            for (int column = 0; column + 1 < m; ++column) {
                int upper_left = (upper_mask >> column) & 1;
                int upper_right = (upper_mask >> (column + 1)) & 1;
                int lower_left = (lower_mask >> column) & 1;
                int lower_right = (lower_mask >> (column + 1)) & 1;

                if (upper_left == upper_right &&
                    upper_right == lower_left &&
                    lower_left == lower_right) {
                    ok = false;
                    break;
                }
            }
            transition_matrix[upper_mask][lower_mask] = ok ? 1 : 0;
        }
    }

    std::string e_str = subtract_one(n_str);
    std::vector<int> bits = to_binary(e_str);

    Matrix result_matrix(state_count);
    for (int i = 0; i < state_count; ++i) {
        result_matrix[i][i] = 1;
    }
    Matrix base_matrix = transition_matrix;

    for (int bit : bits) {
        if (bit) {
            result_matrix = mul(result_matrix, base_matrix, mod);
        }
        base_matrix = mul(base_matrix, base_matrix, mod);
    }

    long long total = 0;
    for (int row = 0; row < state_count; ++row) {
        for (int column = 0; column < state_count; ++column) {
            total = (total + result_matrix[row][column]) % mod;
        }
    }

    std::cout << total << '\n';
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    count_valid_territory_distributions();

    return 0;
}

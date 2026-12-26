#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

struct EditOp {
    std::string action;
    char from_ch;
    char to_ch;
    size_t pos_x;
    size_t pos_y;
};

std::string to_upper_copy(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return s;
}

// Truy vết chuỗi LCS từ bảng DP 2 chiều
std::string lcs_reconstruct(const std::string& X, const std::string& Y) {
    const size_t m = X.size();
    const size_t n = Y.size();
    std::vector<std::vector<int>> dp(m + 1, std::vector<int>(n + 1, 0));

    for (size_t i = 1; i <= m; ++i) {
        for (size_t j = 1; j <= n; ++j) {
            if (X[i - 1] == Y[j - 1]) {
                dp[i][j] = dp[i - 1][j - 1] + 1;
            } else {
                dp[i][j] = std::max(dp[i - 1][j], dp[i][j - 1]);
            }
        }
    }

    std::string lcs;
    size_t i = m, j = n;
    while (i > 0 && j > 0) {
        if (X[i - 1] == Y[j - 1]) {
            lcs.push_back(X[i - 1]);
            --i;
            --j;
        } else if (dp[i - 1][j] >= dp[i][j - 1]) {
            --i;
        } else {
            --j;
        }
    }
    std::reverse(lcs.begin(), lcs.end());
    return lcs;
}

// Căn chỉnh DNA và truy vết danh sách phép biến đổi Levenshtein
void align_and_print(const std::string& X, const std::string& Y) {
    const size_t m = X.size();
    const size_t n = Y.size();
    std::vector<std::vector<int>> dp(m + 1, std::vector<int>(n + 1, 0));

    for (size_t i = 0; i <= m; ++i) dp[i][0] = static_cast<int>(i);
    for (size_t j = 0; j <= n; ++j) dp[0][j] = static_cast<int>(j);

    for (size_t i = 1; i <= m; ++i) {
        for (size_t j = 1; j <= n; ++j) {
            if (X[i - 1] == Y[j - 1]) {
                dp[i][j] = dp[i - 1][j - 1];
            } else {
                dp[i][j] = 1 + std::min({
                    dp[i - 1][j],
                    dp[i][j - 1],
                    dp[i - 1][j - 1]
                });
            }
        }
    }

    std::string aln_x, aln_m, aln_y;
    std::vector<EditOp> ops;
    size_t i = m, j = n;
    while (i > 0 || j > 0) {
        if (i > 0 && j > 0 && X[i - 1] == Y[j - 1] &&
            dp[i][j] == dp[i - 1][j - 1]) {
            ops.push_back({"Match", X[i - 1], Y[j - 1], i, j});
            aln_x.push_back(X[i - 1]);
            aln_m.push_back('|');
            aln_y.push_back(Y[j - 1]);
            --i;
            --j;
        } else if (i > 0 && j > 0 && dp[i][j] == dp[i - 1][j - 1] + 1) {
            ops.push_back({"Replace", X[i - 1], Y[j - 1], i, j});
            aln_x.push_back(X[i - 1]);
            aln_m.push_back('*');
            aln_y.push_back(Y[j - 1]);
            --i;
            --j;
        } else if (i > 0 && dp[i][j] == dp[i - 1][j] + 1) {
            ops.push_back({"Delete", X[i - 1], '-', i, j});
            aln_x.push_back(X[i - 1]);
            aln_m.push_back(' ');
            aln_y.push_back('-');
            --i;
        } else {
            ops.push_back({"Insert", '-', Y[j - 1], i, j});
            aln_x.push_back('-');
            aln_m.push_back(' ');
            aln_y.push_back(Y[j - 1]);
            --j;
        }
    }

    std::reverse(aln_x.begin(), aln_x.end());
    std::reverse(aln_m.begin(), aln_m.end());
    std::reverse(aln_y.begin(), aln_y.end());
    std::reverse(ops.begin(), ops.end());

    const int dist = dp[m][n];
    const size_t max_len = std::max(m, n);
    const double similarity = (max_len == 0)
        ? 100.0
        : (1.0 - static_cast<double>(dist) / static_cast<double>(max_len)) * 100.0;
    const std::string lcs = lcs_reconstruct(X, Y);

    std::cout << "=== DNA SEQUENCE ALIGNMENT DEMO ===\n";
    std::cout << "X (len=" << m << "): " << X << "\n";
    std::cout << "Y (len=" << n << "): " << Y << "\n";
    std::cout << "LCS (len=" << lcs.size() << "): " << lcs << "\n";
    std::cout << "Levenshtein distance: " << dist << "\n";
    std::cout << std::fixed << std::setprecision(2)
              << "Similarity: " << similarity << "%\n\n";

    std::cout << "Alignment:\n";
    std::cout << "  X: " << aln_x << "\n";
    std::cout << "     " << aln_m << "\n";
    std::cout << "  Y: " << aln_y << "\n\n";

    std::cout << "Edit operations (1-based):\n";
    for (const auto& op : ops) {
        if (op.action == "Match") {
            std::cout << "  [Match]   X[" << op.pos_x << "]=" << op.from_ch
                      << " == Y[" << op.pos_y << "]=" << op.to_ch << "\n";
        } else if (op.action == "Replace") {
            std::cout << "  [Replace] X[" << op.pos_x << "]=" << op.from_ch
                      << " -> Y[" << op.pos_y << "]=" << op.to_ch << "\n";
        } else if (op.action == "Delete") {
            std::cout << "  [Delete]  X[" << op.pos_x << "]=" << op.from_ch << "\n";
        } else {
            std::cout << "  [Insert]  " << op.to_ch << " (at Y[" << op.pos_y << "])\n";
        }
    }
}

int main(int argc, char* argv[]) {
    std::string X = "ATGCTAG";
    std::string Y = "AGCTTAG";
    if (argc == 3) {
        X = to_upper_copy(argv[1]);
        Y = to_upper_copy(argv[2]);
    }
    align_and_print(X, Y);
    return 0;
}
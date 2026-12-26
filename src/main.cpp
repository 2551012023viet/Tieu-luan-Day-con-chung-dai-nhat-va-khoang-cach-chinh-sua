#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

// Quy hoạch động bảng tính độ dài LCS
int lcs_dp(const std::string& X, const std::string& Y) {
    int m = static_cast<int>(X.size());
    int n = static_cast<int>(Y.size());
    std::vector<std::vector<int>> dp(m + 1, std::vector<int>(n + 1, 0));

    for (int i = 1; i <= m; ++i) {
        for (int j = 1; j <= n; ++j) {
            if (X[i - 1] == Y[j - 1]) {
                dp[i][j] = dp[i - 1][j - 1] + 1;
            } else {
                dp[i][j] = std::max(dp[i - 1][j], dp[i][j - 1]);
            }
        }
    }
    return dp[m][n];
}

// Quy hoạch động bảng tính khoảng cách chỉnh sửa Levenshtein
int edit_distance_dp(const std::string& X, const std::string& Y) {
    int m = static_cast<int>(X.size());
    int n = static_cast<int>(Y.size());
    std::vector<std::vector<int>> dp(m + 1, std::vector<int>(n + 1, 0));

    for (int i = 0; i <= m; ++i) dp[i][0] = i;
    for (int j = 0; j <= n; ++j) dp[0][j] = j;

    for (int i = 1; i <= m; ++i) {
        for (int j = 1; j <= n; ++j) {
            if (X[i - 1] == Y[j - 1]) {
                dp[i][j] = dp[i - 1][j - 1];
            } else {
                dp[i][j] = 1 + std::min({
                    dp[i - 1][j],      // Xóa ký tự của X
                    dp[i][j - 1],      // Chèn ký tự của Y
                    dp[i - 1][j - 1]   // Thay thế
                });
            }
        }
    }
    return dp[m][n];
}

int main() {
    std::cout << "LCS(ABCB, BDCAB) = " << lcs_dp("ABCB", "BDCAB") << "\n";
    std::cout << "EditDistance(cat, cut) = " << edit_distance_dp("cat", "cut") << "\n";
    return 0;
}
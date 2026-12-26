#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

struct AlgoResult {
    int value = 0;
    uint64_t ops = 0; // Số phép so sánh ký tự
};

namespace detail {

template <bool CountOps>
int lcs_td_helper(const std::string& X, const std::string& Y,
                  size_t i, size_t j, size_t stride,
                  std::vector<int>& memo, uint64_t& ops) {
    if (i == 0 || j == 0) return 0;

    int& res = memo[i * stride + j];
    if (res != -1) return res;

    if constexpr (CountOps) ++ops;
    if (X[i - 1] == Y[j - 1]) {
        res = 1 + lcs_td_helper<CountOps>(X, Y, i - 1, j - 1, stride, memo, ops);
    } else {
        int up = lcs_td_helper<CountOps>(X, Y, i - 1, j, stride, memo, ops);
        int left = lcs_td_helper<CountOps>(X, Y, i, j - 1, stride, memo, ops);
        res = (up > left) ? up : left;
    }
    return res;
}

template <bool CountOps>
int edit_bf_helper(const std::string& X, const std::string& Y,
                   size_t i, size_t j, uint64_t& ops) {
    if (i == 0) return static_cast<int>(j);
    if (j == 0) return static_cast<int>(i);

    if constexpr (CountOps) ++ops;
    if (X[i - 1] == Y[j - 1]) {
        return edit_bf_helper<CountOps>(X, Y, i - 1, j - 1, ops);
    }
    int del = edit_bf_helper<CountOps>(X, Y, i - 1, j, ops);
    int ins = edit_bf_helper<CountOps>(X, Y, i, j - 1, ops);
    int rep = edit_bf_helper<CountOps>(X, Y, i - 1, j - 1, ops);
    return 1 + std::min({del, ins, rep});
}

template <bool CountOps>
int edit_td_helper(const std::string& X, const std::string& Y,
                   size_t i, size_t j, size_t stride,
                   std::vector<int>& memo, uint64_t& ops) {
    if (i == 0) return static_cast<int>(j);
    if (j == 0) return static_cast<int>(i);

    int& res = memo[i * stride + j];
    if (res != -1) return res;

    if constexpr (CountOps) ++ops;
    if (X[i - 1] == Y[j - 1]) {
        res = edit_td_helper<CountOps>(X, Y, i - 1, j - 1, stride, memo, ops);
    } else {
        int del = edit_td_helper<CountOps>(X, Y, i - 1, j, stride, memo, ops);
        int ins = edit_td_helper<CountOps>(X, Y, i, j - 1, stride, memo, ops);
        int rep = edit_td_helper<CountOps>(X, Y, i - 1, j - 1, stride, memo, ops);
        res = 1 + std::min({del, ins, rep});
    }
    return res;
}

} // namespace detail

// ==================== LCS (Dãy con chung dài nhất) ====================

// 1. Vét cạn: duyệt mọi 2^m dãy con của X, kiểm tra có nằm trong Y hay không
// Độ phức tạp thời gian: O(2^m * (m + n)) (hoặc O(2^m * n) khi m <= n)
template <bool CountOps = false>
AlgoResult lcs_brute_force(const std::string& X, const std::string& Y) {
    const size_t m = X.size();
    const size_t n = Y.size();
    if (m >= 63) {
        throw std::overflow_error("lcs_brute_force: do dai m qua lon (>= 63)");
    }

    const uint64_t total_masks = uint64_t{1} << m;
    int best = 0;
    uint64_t ops = 0;

    for (uint64_t mask = 0; mask < total_masks; ++mask) {
        size_t j = 0;
        int len = 0;
        bool valid = true;

        for (size_t i = 0; i < m; ++i) {
            if (mask & (uint64_t{1} << i)) {
                ++len;
                while (j < n && Y[j] != X[i]) {
                    if constexpr (CountOps) ++ops;
                    ++j;
                }
                if (j < n) {
                    if constexpr (CountOps) ++ops; // phép so sánh khớp Y[j] == X[i]
                    ++j;
                } else {
                    valid = false;
                    break;
                }
            }
        }
        if (valid && len > best) best = len;
    }
    return {best, ops};
}

// 2. Đệ quy có ghi nhớ (Top-down DP): O(mn) thời gian, O(mn) bộ nhớ
template <bool CountOps = false>
AlgoResult lcs_top_down(const std::string& X, const std::string& Y) {
    const size_t m = X.size();
    const size_t n = Y.size();
    const size_t stride = n + 1;
    std::vector<int> memo((m + 1) * stride, -1);
    uint64_t ops = 0;
    int val = detail::lcs_td_helper<CountOps>(X, Y, m, n, stride, memo, ops);
    return {val, ops};
}

// 3. Quy hoạch động bảng (Bottom-up DP): O(mn) thời gian, O(mn) bộ nhớ
template <bool CountOps = false>
AlgoResult lcs_bottom_up(const std::string& X, const std::string& Y) {
    const size_t m = X.size();
    const size_t n = Y.size();
    const size_t stride = n + 1;
    std::vector<int> dp((m + 1) * stride, 0);
    uint64_t ops = 0;

    for (size_t i = 1; i <= m; ++i) {
        for (size_t j = 1; j <= n; ++j) {
            if constexpr (CountOps) ++ops;
            if (X[i - 1] == Y[j - 1]) {
                dp[i * stride + j] = dp[(i - 1) * stride + (j - 1)] + 1;
            } else {
                int up = dp[(i - 1) * stride + j];
                int left = dp[i * stride + (j - 1)];
                dp[i * stride + j] = (up > left) ? up : left;
            }
        }
    }
    return {dp[m * stride + n], ops};
}

// 4. Quy hoạch động tối ưu bộ nhớ: O(mn) thời gian, O(min(m, n)) bộ nhớ
template <bool CountOps = false>
AlgoResult lcs_space_opt(const std::string& X, const std::string& Y) {
    const std::string* a = &X;
    const std::string* b = &Y;
    if (a->size() < b->size()) std::swap(a, b); // Đảm bảo b là chuỗi ngắn hơn

    const size_t m = a->size();
    const size_t n = b->size();
    std::vector<int> prev(n + 1, 0), curr(n + 1, 0);
    uint64_t ops = 0;

    for (size_t i = 1; i <= m; ++i) {
        curr[0] = 0;
        for (size_t j = 1; j <= n; ++j) {
            if constexpr (CountOps) ++ops;
            if ((*a)[i - 1] == (*b)[j - 1]) {
                curr[j] = prev[j - 1] + 1;
            } else {
                curr[j] = (prev[j] > curr[j - 1]) ? prev[j] : curr[j - 1];
            }
        }
        std::swap(prev, curr);
    }
    return {prev[n], ops};
}

// ==================== Edit Distance (Levenshtein) ====================

// 1. Đệ quy vét cạn không ghi nhớ (chỉ chạy với m, n <= 11)
template <bool CountOps = false>
AlgoResult edit_brute_force(const std::string& X, const std::string& Y) {
    uint64_t ops = 0;
    int val = detail::edit_bf_helper<CountOps>(X, Y, X.size(), Y.size(), ops);
    return {val, ops};
}

// 2. Đệ quy có ghi nhớ (Top-down DP): O(mn) thời gian, O(mn) bộ nhớ
template <bool CountOps = false>
AlgoResult edit_top_down(const std::string& X, const std::string& Y) {
    const size_t m = X.size();
    const size_t n = Y.size();
    const size_t stride = n + 1;
    std::vector<int> memo((m + 1) * stride, -1);
    uint64_t ops = 0;
    int val = detail::edit_td_helper<CountOps>(X, Y, m, n, stride, memo, ops);
    return {val, ops};
}

// 3. Quy hoạch động bảng (Bottom-up DP): O(mn) thời gian, O(mn) bộ nhớ
template <bool CountOps = false>
AlgoResult edit_bottom_up(const std::string& X, const std::string& Y) {
    const size_t m = X.size();
    const size_t n = Y.size();
    const size_t stride = n + 1;
    std::vector<int> dp((m + 1) * stride, 0);
    uint64_t ops = 0;

    for (size_t i = 0; i <= m; ++i) dp[i * stride] = static_cast<int>(i);
    for (size_t j = 0; j <= n; ++j) dp[j] = static_cast<int>(j);

    for (size_t i = 1; i <= m; ++i) {
        for (size_t j = 1; j <= n; ++j) {
            if constexpr (CountOps) ++ops;
            if (X[i - 1] == Y[j - 1]) {
                dp[i * stride + j] = dp[(i - 1) * stride + (j - 1)];
            } else {
                int del = dp[(i - 1) * stride + j];
                int ins = dp[i * stride + (j - 1)];
                int rep = dp[(i - 1) * stride + (j - 1)];
                dp[i * stride + j] = 1 + std::min({del, ins, rep});
            }
        }
    }
    return {dp[m * stride + n], ops};
}

// 4. Quy hoạch động tối ưu bộ nhớ: O(mn) thời gian, O(min(m, n)) bộ nhớ
template <bool CountOps = false>
AlgoResult edit_space_opt(const std::string& X, const std::string& Y) {
    const std::string* a = &X;
    const std::string* b = &Y;
    if (a->size() < b->size()) std::swap(a, b); // Đảm bảo b là chuỗi ngắn hơn

    const size_t m = a->size();
    const size_t n = b->size();
    std::vector<int> prev(n + 1), curr(n + 1);
    uint64_t ops = 0;

    for (size_t j = 0; j <= n; ++j) prev[j] = static_cast<int>(j);

    for (size_t i = 1; i <= m; ++i) {
        curr[0] = static_cast<int>(i);
        for (size_t j = 1; j <= n; ++j) {
            if constexpr (CountOps) ++ops;
            if ((*a)[i - 1] == (*b)[j - 1]) {
                curr[j] = prev[j - 1];
            } else {
                curr[j] = 1 + std::min({prev[j], curr[j - 1], prev[j - 1]});
            }
        }
        std::swap(prev, curr);
    }
    return {prev[n], ops};
}
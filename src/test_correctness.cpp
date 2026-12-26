#include "algorithms.hpp"

#include <iostream>
#include <random>
#include <string>
#include <vector>

struct KnownCase {
    std::string X;
    std::string Y;
    int expected_lcs;
    int expected_edit;
};

std::string random_string(std::mt19937& rng, size_t len, const std::string& alphabet) {
    std::uniform_int_distribution<size_t> dist(0, alphabet.size() - 1);
    std::string s(len, ' ');
    for (size_t i = 0; i < len; ++i) s[i] = alphabet[dist(rng)];
    return s;
}

int main() {
    // 1. Bộ test nhỏ biết sẵn đáp án (dùng luôn làm ví dụ trong báo cáo)
    const std::vector<KnownCase> known = {
        {"", "", 0, 0},
        {"", "abc", 0, 3},
        {"abc", "", 0, 3},
        {"AAAA", "AAAA", 4, 0},
        {"AAAA", "TTTT", 0, 4},
        {"ABCB", "BDCAB", 3, 3},
        {"ABCBDAB", "BDCABA", 4, 5},
        {"cat", "cut", 2, 1},
        {"kitten", "sitting", 4, 3},
    };

    for (const auto& tc : known) {
        int l1 = lcs_brute_force<true>(tc.X, tc.Y).value;
        int l2 = lcs_top_down<true>(tc.X, tc.Y).value;
        int l3 = lcs_bottom_up<true>(tc.X, tc.Y).value;
        int l4 = lcs_space_opt<true>(tc.X, tc.Y).value;
        if (l1 != tc.expected_lcs || l2 != tc.expected_lcs ||
            l3 != tc.expected_lcs || l4 != tc.expected_lcs) {
            std::cerr << "[FAIL] LCS known case: (" << tc.X << ", " << tc.Y << ")\n";
            return 1;
        }

        int e1 = edit_brute_force<true>(tc.X, tc.Y).value;
        int e2 = edit_top_down<true>(tc.X, tc.Y).value;
        int e3 = edit_bottom_up<true>(tc.X, tc.Y).value;
        int e4 = edit_space_opt<true>(tc.X, tc.Y).value;
        if (e1 != tc.expected_edit || e2 != tc.expected_edit ||
            e3 != tc.expected_edit || e4 != tc.expected_edit) {
            std::cerr << "[FAIL] Edit known case: (" << tc.X << ", " << tc.Y << ")\n";
            return 1;
        }
    }
    std::cout << "[PASS] " << known.size() << " known cases matched all 4 strategies.\n";

    // 2. 200 bộ test ngẫu nhiên nhỏ (so khớp cả vét cạn + 3 bản DP)
    std::mt19937 rng(42);
    std::uniform_int_distribution<size_t> small_len(0, 8);
    const std::string dna = "ACGT";

    for (int t = 0; t < 200; ++t) {
        std::string X = random_string(rng, small_len(rng), dna);
        std::string Y = random_string(rng, small_len(rng), dna);

        int l1 = lcs_brute_force(X, Y).value;
        int l2 = lcs_top_down(X, Y).value;
        int l3 = lcs_bottom_up(X, Y).value;
        int l4 = lcs_space_opt(X, Y).value;
        if (!(l1 == l2 && l2 == l3 && l3 == l4)) {
            std::cerr << "[FAIL] LCS random small: " << X << " vs " << Y << "\n";
            return 1;
        }

        int e1 = edit_brute_force(X, Y).value;
        int e2 = edit_top_down(X, Y).value;
        int e3 = edit_bottom_up(X, Y).value;
        int e4 = edit_space_opt(X, Y).value;
        if (!(e1 == e2 && e2 == e3 && e3 == e4)) {
            std::cerr << "[FAIL] Edit random small: " << X << " vs " << Y << "\n";
            return 1;
        }
    }
    std::cout << "[PASS] 200 small random DNA tests matched all 4 strategies.\n";

    // 3. 100 bộ test ngẫu nhiên vừa (kiểm tra 3 bản DP, gồm cả m != n)
    std::uniform_int_distribution<size_t> med_len(1, 150);
    const std::string alpha = "abcdefghij";

    for (int t = 0; t < 100; ++t) {
        std::string X = random_string(rng, med_len(rng), alpha);
        std::string Y = random_string(rng, med_len(rng), alpha);

        int l2 = lcs_top_down(X, Y).value;
        int l3 = lcs_bottom_up(X, Y).value;
        int l4 = lcs_space_opt(X, Y).value;
        if (!(l2 == l3 && l3 == l4)) {
            std::cerr << "[FAIL] LCS random medium test #" << t << "\n";
            return 1;
        }

        int e2 = edit_top_down(X, Y).value;
        int e3 = edit_bottom_up(X, Y).value;
        int e4 = edit_space_opt(X, Y).value;
        if (!(e2 == e3 && e3 == e4)) {
            std::cerr << "[FAIL] Edit random medium test #" << t << "\n";
            return 1;
        }
    }
    std::cout << "[PASS] 100 medium random tests matched all 3 DP strategies.\n";

    return 0;
}
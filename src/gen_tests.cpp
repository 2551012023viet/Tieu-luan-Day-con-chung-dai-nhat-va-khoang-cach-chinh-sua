#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

std::string random_dna(std::mt19937& rng, size_t len) {
    static const char alphabet[] = "ACGT";
    std::uniform_int_distribution<size_t> dist(0, 3);
    std::string s(len, 'A');
    for (size_t i = 0; i < len; ++i) {
        s[i] = alphabet[dist(rng)];
    }
    return s;
}

void write_case(const fs::path& filepath, const std::string& X, const std::string& Y) {
    std::ofstream fout(filepath);
    if (!fout) {
        std::cerr << "[ERROR] Khong mo duoc file: " << filepath << "\n";
        std::exit(1);
    }
    fout << X.size() << ' ' << Y.size() << '\n' << X << '\n' << Y << '\n';
}

std::string format_name(size_t m, size_t n, const std::string& case_type, int id) {
    std::ostringstream oss;
    oss << 'm' << std::setw(4) << std::setfill('0') << m
        << "_n" << std::setw(4) << std::setfill('0') << n
        << '_' << case_type << '_' << id << ".txt";
    return oss.str();
}

void generate_suite(const fs::path& dir, const std::vector<size_t>& sizes, std::mt19937& rng) {
    fs::create_directories(dir);
    for (size_t n : sizes) {
        // 3 bộ ngẫu nhiên (DNA)
        for (int id = 1; id <= 3; ++id) {
            write_case(dir / format_name(n, n, "random", id), random_dna(rng, n), random_dna(rng, n));
        }
        // 1 bộ giống hệt nhau (tốt nhất cho Edit BF & Top-down DP)
        std::string same = random_dna(rng, n);
        write_case(dir / format_name(n, n, "same", 1), same, same);
        // 1 bộ khác nhau hoàn toàn (xấu nhất cho vét cạn LCS & Edit BF)
        write_case(dir / format_name(n, n, "diff", 1), std::string(n, 'A'), std::string(n, 'T'));
    }
}

int main() {
    std::mt19937 rng(2026); // Seed cố định để tái tạo kết quả

    // 1. Bộ test nhỏ biết sẵn đáp án
    fs::path known_dir = "tests/known";
    fs::create_directories(known_dir);
    struct Known {
        std::string name, X, Y;
        int lcs, edit;
    };
    const std::vector<Known> known_cases = {
        {"k01_abcb_bdcab", "ABCB", "BDCAB", 3, 3},
        {"k02_abcbdab_bdcaba", "ABCBDAB", "BDCABA", 4, 5},
        {"k03_cat_cut", "cat", "cut", 2, 1},
        {"k04_kitten_sitting", "kitten", "sitting", 4, 3},
        {"k05_same_aaaa", "AAAA", "AAAA", 4, 0},
        {"k06_diff_aaaa_tttt", "AAAA", "TTTT", 0, 4},
    };
    std::ofstream exp_out(known_dir / "expected.csv");
    exp_out << "name,m,n,expected_lcs,expected_edit\n";
    for (const auto& tc : known_cases) {
        write_case(known_dir / (tc.name + ".txt"), tc.X, tc.Y);
        exp_out << tc.name << ',' << tc.X.size() << ',' << tc.Y.size()
                << ',' << tc.lcs << ',' << tc.edit << '\n';
    }

    // 2. Ba nhóm kích thước (mỗi nhóm 8 mức, mỗi mức 5 bộ dữ liệu)
    generate_suite("tests/lcs_bf",  {6, 8, 10, 12, 14, 16, 18, 20}, rng);
    generate_suite("tests/edit_bf", {4, 5, 6, 7, 8, 9, 10, 11}, rng);
    generate_suite("tests/dp",      {50, 100, 200, 400, 800, 1500, 3000, 5000}, rng);

    std::cout << "[DONE] Da sinh xong bo test tai thu muc tests/\n";
    return 0;
}
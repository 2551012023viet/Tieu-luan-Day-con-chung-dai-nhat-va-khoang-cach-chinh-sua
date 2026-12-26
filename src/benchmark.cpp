#include "algorithms.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

struct TestFile {
    fs::path path;
    std::string case_type;
    std::string dataset;
};

std::vector<TestFile> load_suite_files(const fs::path& dir) {
    std::vector<TestFile> files;
    for (const auto& entry : fs::directory_iterator(dir)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".txt") continue;
        std::string stem = entry.path().stem().string();
        std::vector<std::string> parts;
        std::stringstream ss(stem);
        std::string item;
        while (std::getline(ss, item, '_')) parts.push_back(item);

        std::string case_type = (parts.size() >= 4) ? parts[2] : "unknown";
        std::string dataset = (parts.size() >= 4) ? parts[3] : stem;
        files.push_back({entry.path(), case_type, dataset});
    }
    std::sort(files.begin(), files.end(),
              [](const TestFile& a, const TestFile& b) { return a.path < b.path; });
    return files;
}

bool read_test(const fs::path& path, size_t& m, size_t& n, std::string& X, std::string& Y) {
    std::ifstream fin(path);
    if (!fin || !(fin >> m >> n >> X >> Y)) return false;
    return X.size() == m && Y.size() == n;
}

template <typename FnTime, typename FnCount>
void run_algorithm(std::ofstream& csv, const std::string& problem, const std::string& algo_name,
                   const std::vector<TestFile>& files, int runs, volatile int& sink,
                   FnTime&& fn_time, FnCount&& fn_count) {
    std::cout << "[RUN] " << problem << " - " << algo_name
              << " (" << files.size() << " files x " << runs << " runs)...\n" << std::flush;

    for (const auto& tf : files) {
        size_t m = 0, n = 0;
        std::string X, Y;
        if (!read_test(tf.path, m, n, X, Y)) {
            std::cerr << "[ERROR] Khong doc duoc: " << tf.path << "\n";
            std::exit(1);
        }

        // Warm-up 1 lần trước khi đo
        sink = fn_time(X, Y).value;

        // Đo số phép toán riêng để không làm lệch thời gian
        AlgoResult counted = fn_count(X, Y);

        for (int r = 1; r <= runs; ++r) {
            auto t0 = std::chrono::steady_clock::now();
            AlgoResult res = fn_time(X, Y);
            auto t1 = std::chrono::steady_clock::now();
            sink = res.value; // Ngăn trình biên dịch tối ưu bỏ lời gọi hàm

            double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
            csv << problem << ',' << algo_name << ','
                << m << ',' << n << ','
                << tf.case_type << ',' << tf.dataset << ','
                << r << ',' << std::fixed << std::setprecision(6) << ms << ','
                << counted.ops << ',' << counted.value << '\n';
        }
    }
}

int main() {
    fs::create_directories("data");
    std::ofstream csv("data/raw_results.csv");
    if (!csv) {
        std::cerr << "[ERROR] Khong tao duoc data/raw_results.csv\n";
        return 1;
    }
    csv << "problem,algorithm,m,n,case_type,dataset,run_id,time_ms,ops,result\n";

    constexpr int RUNS = 5;
    volatile int sink = 0;

    auto lcs_bf_files  = load_suite_files("tests/lcs_bf");
    auto edit_bf_files = load_suite_files("tests/edit_bf");
    auto dp_files      = load_suite_files("tests/dp");

    // Vét cạn
    run_algorithm(csv, "LCS", "brute_force", lcs_bf_files, RUNS, sink,
                  lcs_brute_force<false>, lcs_brute_force<true>);
    run_algorithm(csv, "Edit", "brute_force", edit_bf_files, RUNS, sink,
                  edit_brute_force<false>, edit_brute_force<true>);

    // 3 chiến lược quy hoạch động cho LCS
    run_algorithm(csv, "LCS", "top_down", dp_files, RUNS, sink,
                  lcs_top_down<false>, lcs_top_down<true>);
    run_algorithm(csv, "LCS", "bottom_up", dp_files, RUNS, sink,
                  lcs_bottom_up<false>, lcs_bottom_up<true>);
    run_algorithm(csv, "LCS", "space_opt", dp_files, RUNS, sink,
                  lcs_space_opt<false>, lcs_space_opt<true>);

    // 3 chiến lược quy hoạch động cho Edit Distance
    run_algorithm(csv, "Edit", "top_down", dp_files, RUNS, sink,
                  edit_top_down<false>, edit_top_down<true>);
    run_algorithm(csv, "Edit", "bottom_up", dp_files, RUNS, sink,
                  edit_bottom_up<false>, edit_bottom_up<true>);
    run_algorithm(csv, "Edit", "space_opt", dp_files, RUNS, sink,
                  edit_space_opt<false>, edit_space_opt<true>);

    std::cout << "[DONE] Da luu so lieu tho tai data/raw_results.csv\n";
    return 0;
}
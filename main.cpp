#include <iostream>
#include <numeric>
#include <vector>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
#include <omp.h>
#include "sequential_algorithm.h"
#include "parallel_algorithm.h"
// TODO: Try the execution of the program using Sanitizer. It's possible to generate flame graph here?
constexpr int iterator = 7; // Number of iterations to report metrics.
constexpr size_t weak_base_workload = 400000;

struct SchedTest {
    std::string name;
    omp_sched_t kind;
    int chunk_size;
};

// Ensures the selected target index does not share an 8-byte DES prefix with any earlier entry
size_t resolve_collision_free_target(const std::vector<std::string>& dictionary, size_t desired_idx) {
    if (desired_idx >= dictionary.size()) {
        desired_idx = dictionary.size() - 1;
    }
    while (desired_idx < dictionary.size()) {
        std::string prefix8 = dictionary[desired_idx].substr(0, 8);
        bool has_earlier_collision = false;
        for (size_t i = 0; i < desired_idx; ++i) {
            if (dictionary[i].compare(0, 8, prefix8) == 0) {
                has_earlier_collision = true;
                break;
            }
        }
        if (!has_earlier_collision) {
            return desired_idx;
        }
        ++desired_idx;
    }
    return dictionary.size() - 1;
}

int main() {
    std::vector<std::string> dictionary;
    std::string temp;
    std::vector<double> results;
    std::vector<size_t> params = {1000000, 7000000, 14000000};
    std::vector threads = {1, 2, 4, 8, 10, 12, 16, 32};

    std::ifstream file("rockyou.txt");
    if (!file.is_open()) {
        std::cerr << "Error: cannot open rockyou.txt\n";
        return 1;
    }

    dictionary.reserve(15000000);
    double preprocessing_start_time = omp_get_wtime();
    while (std::getline(file, temp)) {
        dictionary.push_back(temp);
    }
    double preprocessing_end_time = omp_get_wtime();
    file.close();

    std::cout << "Loading completed. Password read: " << dictionary.size()
              << " - Preprocessing time: " << preprocessing_end_time - preprocessing_start_time
              << "s\n\n";

    // STRONG SCALING & SEQUENTIAL BASELINE (Dynamic, chunk = 1000)
    omp_set_schedule(omp_sched_dynamic, 1000);

    std::cout << "=== STRONG SCALING & SEQUENTIAL BASELINE ===\n";
    std::ofstream strong_csv("strong_scaling_results.csv");
    strong_csv << "Target,Threads,Mean,Min,Max,StDev\n";

    for (size_t raw_param : params) {
        size_t param = resolve_collision_free_target(dictionary, raw_param);
        std::cout << "Test Target: " << param << " (requested: " << raw_param << ")\n";

        results.clear();
        for (int i = 0; i < iterator; i++) {
            double time_i = sequential_algorithm(dictionary, param);
            if (i >= 2) {
                results.push_back(time_i);
            }
        }

        double seq_mean = std::accumulate(results.begin(), results.end(), 0.0) / results.size();
        double seq_max = *std::max_element(results.begin(), results.end());
        double seq_min = *std::min_element(results.begin(), results.end());
        double seq_sq = std::inner_product(results.begin(), results.end(), results.begin(), 0.0);
        double seq_stdev = std::sqrt(std::max(0.0, seq_sq / results.size() - seq_mean * seq_mean));

        std::cout << "Sequential Baseline | Mean: " << seq_mean << "s\n";
        strong_csv << param << ",0," << seq_mean << "," << seq_min << "," << seq_max << "," << seq_stdev << "\n";
        strong_csv.flush();

        for (int t : threads) {
            results.clear();
            for (int i = 0; i < iterator; i++) {
                double time_i = parallel_algorithm(dictionary, param, t);
                if (i >= 2) {
                    results.push_back(time_i);
                }
            }

            double mean = std::accumulate(results.begin(), results.end(), 0.0) / results.size();
            double max = *std::max_element(results.begin(), results.end());
            double min = *std::min_element(results.begin(), results.end());
            double sq_sum = std::inner_product(results.begin(), results.end(), results.begin(), 0.0);
            double stdev = std::sqrt(std::max(0.0, sq_sum / results.size() - mean * mean));

            std::cout << "Threads: " << t << " | Mean: " << mean << "s | StDev: " << stdev << "\n";
            strong_csv << param << "," << t << "," << mean << "," << min << "," << max << "," << stdev << "\n";
            strong_csv.flush();
        }
    }
    strong_csv.close();

    // WEAK SCALING (Dynamic, chunk = 1000, collision-free targets)
    omp_set_schedule(omp_sched_dynamic, 1000);

    std::cout << "\n=== WEAK SCALING ===\n";
    std::cout << "Base workload per thread: " << weak_base_workload << "\n";
    std::ofstream weak_csv("weak_scaling_results.csv");
    weak_csv << "Target,Threads,Mean,Min,Max,StDev\n";

    for (int t : threads) {
        size_t weak_param = resolve_collision_free_target(dictionary, weak_base_workload * static_cast<size_t>(t));

        results.clear();
        for (int i = 0; i < iterator; i++) {
            double time_i = parallel_algorithm(dictionary, weak_param, t);
            if (i >= 2) {
                results.push_back(time_i);
            }
        }

        double mean = std::accumulate(results.begin(), results.end(), 0.0) / results.size();
        double max = *std::max_element(results.begin(), results.end());
        double min = *std::min_element(results.begin(), results.end());
        double sq_sum = std::inner_product(results.begin(), results.end(), results.begin(), 0.0);
        double stdev = std::sqrt(std::max(0.0, sq_sum / results.size() - mean * mean));

        std::cout << "Threads: " << t << " | Target: " << weak_param
                  << " | Mean: " << mean << "s | StDev: " << stdev << "\n";
        weak_csv << weak_param << "," << t << "," << mean << "," << min << "," << max << "," << stdev << "\n";
        weak_csv.flush();
    }
    weak_csv.close();

    // SCHEDULING POLICIES COMPARISON (Physical cores = 10)
    constexpr int physical_cores = 10;
    std::vector<size_t> sched_raw_targets = {1000000, 14000000};
    std::vector<SchedTest> schedules = {
        {"Static_Default", omp_sched_static, 0},
        {"Static_1000",    omp_sched_static, 1000},
        {"Static_10000",   omp_sched_static, 10000},
        {"Dynamic_1000",   omp_sched_dynamic, 1000},
        {"Dynamic_10000",  omp_sched_dynamic, 10000},
        {"Guided_1000",    omp_sched_guided, 1000}
    };

    std::cout << "\n=== SCHEDULING POLICIES (Threads = " << physical_cores << ") ===\n";
    std::ofstream sched_csv("scheduling_results.csv");
    sched_csv << "Schedule,Target,Threads,Mean,Min,Max,StDev\n";

    for (size_t raw_target : sched_raw_targets) {
        size_t target = resolve_collision_free_target(dictionary, raw_target);
        std::cout << "\n--- Target Index: " << target << " ---\n";

        for (const auto& sched : schedules) {
            omp_set_schedule(sched.kind, sched.chunk_size);
            results.clear();

            for (int i = 0; i < iterator; i++) {
                double time_i = parallel_algorithm(dictionary, target, physical_cores);
                if (i >= 2) {
                    results.push_back(time_i);
                }
            }

            double mean = std::accumulate(results.begin(), results.end(), 0.0) / results.size();
            double max = *std::max_element(results.begin(), results.end());
            double min = *std::min_element(results.begin(), results.end());
            double sq_sum = std::inner_product(results.begin(), results.end(), results.begin(), 0.0);
            double stdev = std::sqrt(std::max(0.0, sq_sum / results.size() - mean * mean));

            std::cout << sched.name << " | Mean: " << mean << "s | StDev: " << stdev << "\n";
            sched_csv << sched.name << "," << target << "," << physical_cores << ","
                      << mean << "," << min << "," << max << "," << stdev << "\n";
            sched_csv.flush();
        }
    }
    sched_csv.close();
    std::cout << "\nAll benchmarks completed. Data saved to CSV files." << std::endl;
    return 0;
}
#include <iostream>
#include <numeric>
#include <vector>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
#include <omp.h>
#include "sequential_algorithm .h"
#include "parallel_algorithm.h"

// TODO: Try the xecution of the program using Sanitizer
constexpr int iterator = 7; // Number of iterations to report metrics.
constexpr size_t weak_base_workload = 400000; // Base workload for Weak Scaling. Maximum test case with 32 thread reached 12.800.000, inside dictionary limits (14.3M).

int main() {
    std::vector<std::string> dictionary;
    std::string temp;
    std::vector<double> results;
    std::vector<size_t> params = {1000000 , 7000000, 14000000}; // Iterator in dictionary vector
    std::vector threads = {1, 2, 4, 8, 10, 12, 16, 32}; // Physical core limit: 10 & logic thread limit: 12

    // Initialization of input stream with as rockyou.txt file
    std::ifstream file("rockyou.txt");

    if (!file.is_open()) {
        std::cerr << "Error: cannot open rockyou.txt\n";
        return 1;
    }

    // std::getline function  needs stream input not string "rockyou.txt"
    double preprocessing_start_time = omp_get_wtime();
    while (std::getline(file, temp)) {
        dictionary.push_back(temp);
    }
    double preprocessing_end_time = omp_get_wtime();
    file.close();
    std::cout << "Loading completed. Password read: " << dictionary.size()
              << " - Preprocessing time: " <<  preprocessing_end_time - preprocessing_start_time
              << "s" << std::endl;

    std::cout << "=== STRONG SCALING & SEQUENTIAL BASELINE ===\n";
    std::ofstream strong_csv("strong_scaling_results.csv");
    strong_csv << "Target,Threads,Mean,Min,Max,StDev\n";

    for (size_t param: params) {
        std::cout << "Test Target:  " << param << std::endl;

        results.clear();
        for (int i = 0; i < iterator; i++) {
            double time_i = sequential_algorithm(dictionary, param);
            if (i >= 2) { // The first two round are used for warm up
                results.push_back(time_i);
            }
        }

        double seq_mean = std::accumulate(results.begin(), results.end(), 0.0) / results.size();
        std::cout << "Sequential Baseline | Mean: " << seq_mean << "s\n";
        // '0' identifies sequential execution
        strong_csv << param << ",0," << seq_mean << "," << seq_mean << "," << seq_mean << ",0\n";
        strong_csv.flush();

        for (int t: threads) {
            results.clear();
            for (int i = 0; i < iterator; i++) {
                double time_i = parallel_algorithm(dictionary, param, t);
                if (i >= 2) { // The first two round are used for warm up
                    results.push_back(time_i);
                }
            }

            double mean = std::accumulate(results.begin(), results.end(), 0.0) / results.size();
            double max = *std::max_element(results.begin(), results.end());
            double min = *std::min_element(results.begin(), results.end());
            double sq_sum = std::inner_product(results.begin(), results.end(), results.begin(), 0.0);
            double stdev = std::sqrt(sq_sum / results.size() - mean * mean);

            std::cout << "Threads: " << t
                      << " | Mean:  " << mean
                      << " | StDev: " << stdev << std::endl;

            strong_csv << param << "," << t << "," << mean << "," << min << "," << max << "," << stdev << std::endl;
            strong_csv.flush();
        }
    }
    strong_csv.close();

    std::cout << "\n=== WEAK SCALING ===\n";
    std::cout << "Base workload for thread: " << weak_base_workload << "\n";
    std::ofstream weak_csv("weak_scaling_results.csv");
    weak_csv << "Target,Threads,Mean,Min,Max,StDev\n";

    for (int t : threads) {
        size_t weak_param = weak_base_workload * t;
        // Out of Bounds protection
        if (weak_param >= dictionary.size()) {
            weak_param = dictionary.size() - 1;
        }

        results.clear();
        for (int i = 0; i < iterator; i++) {
            double time_i = parallel_algorithm(dictionary, weak_param, t);
            if (i >= 2) results.push_back(time_i);
        }

        double mean = std::accumulate(results.begin(), results.end(), 0.0) / results.size();
        double max = *std::max_element(results.begin(), results.end());
        double min = *std::min_element(results.begin(), results.end());
        double sq_sum = std::inner_product(results.begin(), results.end(), results.begin(), 0.0);
        double stdev = std::sqrt(sq_sum / results.size() - mean * mean);

        std::cout << "Threads: " << t
                      << " | Mean:  " << mean
                      << " | StDev: " << stdev << std::endl;
        weak_csv << weak_param << "," << t << "," << mean << "," << min << "," << max << "," << stdev << "\n";
        weak_csv.flush();
    }
    weak_csv.close();

    std::cout << "\nAll benchmarks completed. Data saved to CSV files." << std::endl;
    return 0;
}


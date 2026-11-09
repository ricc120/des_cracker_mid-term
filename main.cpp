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

constexpr int iterator = 7; // Number of iterations to report metrics.

int main() {
    std::vector<std::string> dictionary;
    std::string temp;
    std::vector<double> results;
    // TODO: implement weak scaling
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

    std::ofstream csv_file("benchmark_results.csv");
    csv_file << "Target,Threads,Mean,Min,Max,StDev\n";

    for (size_t param: params) {
        results.clear();
        std::cout << "Test Target:  " << param << std::endl;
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

            csv_file << param << "," << t << "," << mean << "," << min << "," << max << "," << stdev << std::endl;
            csv_file.flush();
        }
    }

    csv_file.close();
    return 0;
}


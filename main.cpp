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

// TODO: Try the execution of the program using Sanitizer
constexpr int iterator = 7; // Number of iterations to report metrics.
constexpr int optimal_threads = 10; // Set the number of threads to the physical 10 cores of CPU to isolate the effect of scheduling

struct SchedTest {
    std::string name;
    omp_sched_t kind;
    int chunk_size;
};

int main() {
    std::vector<std::string> dictionary;
    std::string temp;
    std::vector<double> results;
    std::vector<size_t> params = {1000000, 14000000}; // Iterator in dictionary vector

    std::vector<SchedTest> schedules = {
        {"Static_Default", omp_sched_static, 0},
        {"Static_1000", omp_sched_static, 1000},
        {"Static_10000", omp_sched_static, 10000},
        {"Dynamic_1000", omp_sched_dynamic, 1000},
        {"Dynamic_10000", omp_sched_dynamic, 10000},
        {"Guided_1000", omp_sched_guided, 1000}
    };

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

    std::ofstream sched_csv("scheduling_results.csv");
    sched_csv << "Schedule,Target,Mean,Min,Max,StDev\n";

    std::cout << "=== SCHEDULING STRATEGIES BENCHMARK (Threads = " << optimal_threads << ") ===\n";

    for (size_t param: params) {
        std::cout << "Test Target:  " << param << std::endl;

        for (const auto& sched: schedules) {
            omp_set_schedule(sched.kind, sched.chunk_size);
            results.clear();

            for (int i = 0; i < iterator; i++) {
                double time_i = parallel_algorithm(dictionary, param, optimal_threads);
                if (i >= 2) { // The first two round are used for warm up
                    results.push_back(time_i);
                }
            }

        double mean = std::accumulate(results.begin(), results.end(), 0.0) / results.size();
        double max = *std::max_element(results.begin(), results.end());
        double min = *std::min_element(results.begin(), results.end());
        double sq_sum = std::inner_product(results.begin(), results.end(), results.begin(), 0.0);
        double stdev = std::sqrt(sq_sum / results.size() - mean * mean);

        std::cout << " | Mean:  " << mean << " | StDev: " << stdev << std::endl;
        sched_csv << sched.name << "," << param << "," << mean << ","
                  << min << "," << max << "," << stdev << std::endl;
        sched_csv.flush();
        }
    }

    sched_csv.close();
    std::cout << "\nAll benchmarks completed. Data saved to CSV files." << std::endl;
    return 0;
}


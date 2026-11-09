#include <iostream>
#include <numeric>
#include <vector>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
#include "sequential_algorithm .h"
#include "parallel_algorithm.h"

constexpr int iterator = 7; // Number of iterations to report metrics.

int main() {
    std::vector<double> results;
    std::vector<std::string> dictionary;
    std::string temp;
    std::vector<size_t> params = {1000000 , 7000000, 14000000}; // Iterator in dictionary vector
    std::vector threads = {1, 2, 4, 8, 16, 32};

    // Initialization of input stream with as rockyou.txt file
    std::ifstream file("rockyou.txt");

    if (!file.is_open()) {
        std::cerr << "Error: cannot open rockyou.txt\n";
        return 1;
    }

    // std::getline function  needs stream input not string "rockyou.txt"
    while (std::getline(file, temp)) {
        dictionary.push_back(temp);
    }
    file.close();
    std::cout << "Loading completed. Password read: " << dictionary.size() << std::endl;

    for (size_t param: params) {
        std::cout << "Test Target:  " << param << std::endl;
        results.clear();
        for (int t: threads) {
            std::cout << "Number of thread:  " << t << std::endl;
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

            std::cout << " Mean = " << mean << std::endl;
            std::cout << " Max = " << max << std::endl;
            std::cout << " Min = " << min << std::endl;
            std::cout << " StDev = " << stdev << std::endl;

        }

    }
    return 0;
}


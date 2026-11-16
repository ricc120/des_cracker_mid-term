//
// Created by ricca on 07/11/2026.
//
#include <cstring>
#include <iostream>
#include <string>
#include <vector>
#include "omp.h"
#include "crypt.h"

double parallel_algorithm(const std::vector<std::string>& dictionary, std::size_t length, int num_threads) {
    // Setup password to test
    const char* password = dictionary[length].c_str();
    const char* salt = "ab";

    struct crypt_data data;
    data.initialized = 0; // Initialization to 0 is mandatory before the use

    // crypt_r needs struct pointer of the local data to avoid race conditions
    std::string target_hash_str = crypt_r(password, salt, &data);
    const char* target_hash = target_hash_str.c_str();

    // Shared variables for threads communication
    std::string cracked_password;
    bool found = false;

    double start_time = omp_get_wtime(); // Parallel program's time started here

    #pragma omp parallel num_threads(num_threads) shared(dictionary, target_hash, cracked_password, found) // Explicit scope of shared variables
    {
        struct crypt_data attack_data; // Automatically made private variable inside parallel region
        attack_data.initialized = 0;

        #pragma omp for schedule(dynamic, 1000) //TODO: try different chunks and type of scheduling e.g runtime
        for (size_t i = 0; i < dictionary.size(); i++) {
            bool local_found;
            #pragma omp atomic read
            local_found = found; // Data race during reading found variable for the early exit

            // Early exit if one thread finds the password
            if (local_found) {
                continue;
            }

            char* predicted_hash = crypt_r(dictionary[i].c_str(), salt, &attack_data);

            // Pointer validity check and textual string comparison
            if (predicted_hash != nullptr && strcmp(predicted_hash, target_hash) == 0) {

                // Critical section, only one thread at once can compute the result
                #pragma omp critical
                {
                    if (!found) {
                        found = true;
                        cracked_password = dictionary[i];
                        // std::cout << "Predicted hash " << predicted_hash << " Actual hash " << target_hash<< std::endl;

                    }
                }
            }
        }

    }

    double end_time = omp_get_wtime();
    return end_time-start_time;
}

//
// Created by ricca on 23/10/2026.
//
#include <iostream>
#include <vector>
#include <string>
#include <crypt.h>
#include <cstring>
#include <omp.h>

double sequential_algorithm(const std::vector<std::string>& dictionary, std::size_t length) {

    // Setup password to test
    const char* password = dictionary[length].c_str();
    const char* salt = "ab";

    struct crypt_data data;
    data.initialized = 0; // Initialization to 0 is mandatory before the use

    // crypt_r needs struct pointer of the local data to avoid race conditions
    std::string target_hash_str = crypt_r(password, salt, &data);
    char* target_hash = crypt_r(password, salt, &data);

    double start_time = omp_get_wtime(); // Sequential program's time started here

    struct crypt_data attack_data;
    attack_data.initialized = 0;
    std::string cracked_password;

    for (size_t i = 0; i < dictionary.size(); i++) {
        char* predicted_hash = crypt_r(dictionary[i].c_str(), salt, &attack_data);

        // Pointer validity check and textual string comparison
        if (predicted_hash != nullptr && strcmp(predicted_hash, target_hash) == 0) {
            cracked_password = dictionary[i];
            break;
        }
    }

    double end_time = omp_get_wtime();
    return end_time-start_time;
}
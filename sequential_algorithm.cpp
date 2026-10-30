//
// Created by ricca on 23/10/2026.
//
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <crypt.h>
#include <cstring>
#include <omp.h>

void sequential_algorithm() {
    std::vector<std::string> dictionary;
    std::string temp;

    // Initialization of input stream with as rockyou.txt file
    std::ifstream file("rockyou.txt");

    if (!file.is_open()) {
        std::cerr << "Error: cannot open rockyou.txt\n";
    }

    // std::getline function  needs stream input not string "rockyou.txt"
    while (std::getline(file, temp)) {
        dictionary.push_back(temp);
    }
    file.close();
    std::cout << "Loading completed. Password read: " << dictionary.size() << "\n";

    // Setup password to test
    size_t iterator = 10000000; // TODO: change this value to see what happen to execution time
    const char* password = dictionary[iterator].c_str();
    const char* salt = "ab";


    struct crypt_data data;
    data.initialized = 0; // Initialization to 0 is mandatory before the use

    // crypt_r needs struct pointer of the local data to avoid race conditions
    char* target_hash = crypt_r(password, salt, &data);

    double start_time = omp_get_wtime(); // Sequential program's time started here

    struct crypt_data attack_data;
    attack_data.initialized = 0;
    bool found = false;
    std::string cracked_password = "";

    for (size_t i = 0; i <= dictionary.size(); i++) {

        char* predicted_hash = crypt_r(dictionary[i].c_str(), salt, &attack_data);

        // Pointer validity check and textual string comparison
        if (strcmp(predicted_hash, target_hash) == 0 && predicted_hash != nullptr) {
            found = true;
            cracked_password = dictionary[i];
            std::cout << "DES cracked with success!" << std::endl;
            std::cout << cracked_password << " equals to" << target_hash << "\n";
            break;
        }
    }

    double end_time = omp_get_wtime();
    std::cout << "Time elapsed: " << end_time - start_time << " seconds";
}
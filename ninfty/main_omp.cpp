#include <string>
#include <iostream>
#include "group_data/Cpqrs.h"
#include "ninfty_omp.h"

// Compile with the command
// g++ -std=c++20 -fopenmp -O2 -march=native main_omp.cpp -o main_omp
int main() {
    transferFind(true, ALL);
    return 0;
}
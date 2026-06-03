#include <mpi.h>
#include <string>
#include <iostream>
#include "group_data/Cpqr.h"
#include "ninfty_mpi.h"

// Compile with the command similar to (this is specific to OpenMPI compiler)  
// mpic++ -std=c++20 -fopenmp -O2 -march=native main_mpi_omp.cpp -o main_mpi_omp
// run with command
// mpirun -np 4 --bind-to core ./main_mpi_omp
int main() {
    
    MPI_Init(NULL, NULL);

    transferFind(true, ALL);

    MPI_Finalize();

    return 0;
}
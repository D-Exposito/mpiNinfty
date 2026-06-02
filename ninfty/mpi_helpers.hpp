#pragma once
#include <mpi.h>
#include <omp.h>
#include <vector>
#include <unordered_set>

/* SERIALIZATION

MPI can only send primitive types, so we convert the vector of transfer systems (which are vector<unsigned>) to a longer vector<unsigned>.
The flat vector contains the number of transfer systems as the first element, and each tr. system is included after its number of elements.
This procedure is undone in the receiving end to regain the input information. Example:

System 1: [0, 2, 5]
System 2: [1, 3]

Serialized: [2, 3, 0, 2, 5, 2, 1, 3]
             n  s_1         s_2  

Where n= number of systems, s_1= size of system 1, s_2= size of system 2

*/
// Serialize a vector of vectors into a flat buffer
std::vector<unsigned> serializeVectors(const std::vector<std::vector<unsigned>>& data) {
    std::vector<unsigned> buffer;
    buffer.push_back(data.size()); // Number of transfer systems
    
    for(const auto& vec : data) {
        buffer.push_back(vec.size()); // Size of current tr. system
        buffer.insert(buffer.end(), vec.begin(), vec.end()); // Tr. system data
    }
    return buffer;
}

// Deserialize a flat buffer back into vectors
std::vector<std::vector<unsigned>> deserializeVectors(const std::vector<unsigned>& buffer) {
    std::vector<std::vector<unsigned>> result;
    
    if(buffer.empty()) return result;
    
    size_t idx = 0;
    unsigned num_vectors = buffer[idx++];
    
    for(unsigned i = 0; i < num_vectors; ++i) {
        unsigned vec_size = buffer[idx++];
        std::vector<unsigned> vec(buffer.begin() + idx, buffer.begin() + idx + vec_size);
        result.push_back(vec);
        idx += vec_size;
    }
    
    return result;
}


// SEND AND RECEIVE GENERATED TRANSFER SYSTEMS
// Send serialized data to a remote process
void sendVectorData(const std::vector<std::vector<unsigned>>& local_data, int dest_rank) {
    
    std::vector<unsigned> serialized = serializeVectors(local_data);
    
    // Send size of data first
    unsigned buffer_size = serialized.size();
    MPI_Send(&buffer_size, 1, MPI_UNSIGNED, dest_rank, 0, MPI_COMM_WORLD);
    
    // Send data
    if(buffer_size > 0) {
        MPI_Send(serialized.data(), buffer_size, MPI_UNSIGNED, dest_rank, 1, MPI_COMM_WORLD);
    }
}

// Receive serialized data from a remote process
std::vector<std::vector<unsigned>> receiveVectorData(int source_rank) {
    // Receive size of data
    unsigned buffer_size;
    MPI_Recv(&buffer_size, 1, MPI_UNSIGNED, source_rank, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    
    // Receive data
    std::vector<unsigned> serialized(buffer_size);
    if(buffer_size > 0) {
        MPI_Recv(serialized.data(), buffer_size, MPI_UNSIGNED, source_rank, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
    
    return deserializeVectors(serialized);
}


// LOAD BALANCING: random permutation of communications
// All processes need to exchange information to eliminate duplicates.
// To make it less probable that we accumulate significantly more transfer systems on one node,
// we permute the communication order on each generation iteration.
std::vector<int> permuteRanks(int size, unsigned int seed) {
    // Initialize permutation [0, 1, 2, ..., size-1]
    std::vector<int> permutation(size);
    for (int i = 0; i < size; ++i) {
        permutation[i] = i;
    }
    
    // If the seed is the same all processes will have the same permutation
    std::mt19937 gen(seed);
    std::shuffle(permutation.begin(), permutation.end(), gen);
    
    return permutation;
}
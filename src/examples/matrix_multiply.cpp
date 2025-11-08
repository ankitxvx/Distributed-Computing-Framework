#include <mpi.h>
#include <iostream>
#include <vector>
#include <chrono>

// Simple distributed matrix multiplication example
int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);
    
    int world_size, rank;
    MPI_Comm_size(MPI_COMM_WORLD, &world_size);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    
    int matrix_size = 1000;
    if (argc > 1) {
        matrix_size = std::atoi(argv[1]);
    }
    
    if (rank == 0) {
        std::cout << "Distributed Matrix Multiplication\n";
        std::cout << "Matrix size: " << matrix_size << "x" << matrix_size << "\n";
        std::cout << "Number of processes: " << world_size << "\n\n";
    }
    
    // Calculate rows per process
    int rows_per_proc = matrix_size / world_size;
    int extra_rows = matrix_size % world_size;
    
    std::vector<double> A_local(rows_per_proc * matrix_size);
    std::vector<double> B(matrix_size * matrix_size);
    std::vector<double> C_local(rows_per_proc * matrix_size);
    
    auto start = std::chrono::high_resolution_clock::now();
    
    if (rank == 0) {
        // Initialize matrices (simplified)
        for (int i = 0; i < matrix_size * matrix_size; i++) {
            B[i] = static_cast<double>(rand()) / RAND_MAX;
        }
    }
    
    // Broadcast matrix B to all processes
    MPI_Bcast(B.data(), matrix_size * matrix_size, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    
    // Scatter matrix A
    if (rank == 0) {
        std::vector<double> A_full(matrix_size * matrix_size);
        for (int i = 0; i < matrix_size * matrix_size; i++) {
            A_full[i] = static_cast<double>(rand()) / RAND_MAX;
        }
        MPI_Scatter(A_full.data(), rows_per_proc * matrix_size, MPI_DOUBLE,
                    A_local.data(), rows_per_proc * matrix_size, MPI_DOUBLE,
                    0, MPI_COMM_WORLD);
    } else {
        MPI_Scatter(nullptr, rows_per_proc * matrix_size, MPI_DOUBLE,
                    A_local.data(), rows_per_proc * matrix_size, MPI_DOUBLE,
                    0, MPI_COMM_WORLD);
    }
    
    // Perform local matrix multiplication
    for (int i = 0; i < rows_per_proc; i++) {
        for (int j = 0; j < matrix_size; j++) {
            C_local[i * matrix_size + j] = 0.0;
            for (int k = 0; k < matrix_size; k++) {
                C_local[i * matrix_size + j] += 
                    A_local[i * matrix_size + k] * B[k * matrix_size + j];
            }
        }
    }
    
    // Gather results
    if (rank == 0) {
        std::vector<double> C(matrix_size * matrix_size);
        MPI_Gather(C_local.data(), rows_per_proc * matrix_size, MPI_DOUBLE,
                   C.data(), rows_per_proc * matrix_size, MPI_DOUBLE,
                   0, MPI_COMM_WORLD);
        
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed = end - start;
        
        std::cout << "Matrix multiplication completed!\n";
        std::cout << "Execution time: " << elapsed.count() << " seconds\n";
        std::cout << "Sample result C[0][0]: " << C[0] << "\n";
    } else {
        MPI_Gather(C_local.data(), rows_per_proc * matrix_size, MPI_DOUBLE,
                   nullptr, rows_per_proc * matrix_size, MPI_DOUBLE,
                   0, MPI_COMM_WORLD);
    }
    
    MPI_Finalize();
    return 0;
}

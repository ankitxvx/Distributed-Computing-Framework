#include <mpi.h>
#include <iostream>
#include <random>
#include <chrono>

// Monte Carlo Pi estimation using distributed computing
int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);
    
    int world_size, rank;
    MPI_Comm_size(MPI_COMM_WORLD, &world_size);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    
    long long total_points = 1000000000LL;
    if (argc > 1) {
        total_points = std::atoll(argv[1]);
    }
    
    long long points_per_proc = total_points / world_size;
    
    if (rank == 0) {
        std::cout << "Monte Carlo Pi Estimation\n";
        std::cout << "Total points: " << total_points << "\n";
        std::cout << "Number of processes: " << world_size << "\n";
        std::cout << "Points per process: " << points_per_proc << "\n\n";
    }
    
    auto start = std::chrono::high_resolution_clock::now();
    
    // Random number generation
    std::random_device rd;
    std::mt19937 gen(rd() + rank); // Seed with rank for different sequences
    std::uniform_real_distribution<double> dis(0.0, 1.0);
    
    // Count points inside circle
    long long inside_circle = 0;
    for (long long i = 0; i < points_per_proc; i++) {
        double x = dis(gen);
        double y = dis(gen);
        
        if (x * x + y * y <= 1.0) {
            inside_circle++;
        }
    }
    
    // Reduce results to master
    long long total_inside = 0;
    MPI_Reduce(&inside_circle, &total_inside, 1, MPI_LONG_LONG, 
               MPI_SUM, 0, MPI_COMM_WORLD);
    
    if (rank == 0) {
        double pi_estimate = 4.0 * static_cast<double>(total_inside) / total_points;
        
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed = end - start;
        
        std::cout << "Computation completed!\n";
        std::cout << "Points inside circle: " << total_inside << "\n";
        std::cout << "Estimated Pi: " << pi_estimate << "\n";
        std::cout << "Actual Pi: " << 3.14159265358979323846 << "\n";
        std::cout << "Error: " << std::abs(pi_estimate - 3.14159265358979323846) << "\n";
        std::cout << "Execution time: " << elapsed.count() << " seconds\n";
        std::cout << "Throughput: " << (total_points / elapsed.count() / 1e6) 
                  << " million points/second\n";
    }
    
    MPI_Finalize();
    return 0;
}

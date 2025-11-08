#include <mpi.h>
#include <iostream>
#include <memory>
#include <vector>
#include "master_node.h"
#include "worker_node.h"
#include "task.h"

using namespace distributed;

int main(int argc, char* argv[]) {
    // Initialize MPI
    MPI_Init(&argc, &argv);
    
    int world_size, rank;
    MPI_Comm_size(MPI_COMM_WORLD, &world_size);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    
    if (world_size < 2) {
        if (rank == 0) {
            std::cerr << "Error: This program requires at least 2 processes (1 master, 1+ workers)\n";
            std::cerr << "Usage: mpirun -np <num_processes> ./distributed_framework_main\n";
        }
        MPI_Finalize();
        return 1;
    }
    
    try {
        if (rank == 0) {
            // Master node
            std::cout << "===== Distributed Computing Framework =====\n";
            std::cout << "Master node initialized with " << (world_size - 1) << " workers\n";
            std::cout << "==========================================\n\n";
            
            MasterNode master(world_size, rank);
            
            // Create sample tasks
            std::cout << "Creating sample computation tasks...\n";
            for (int i = 0; i < 20; i++) {
                // Generate sample data
                std::vector<double> data;
                for (int j = 0; j < 1000; j++) {
                    data.push_back(static_cast<double>(rand()) / RAND_MAX);
                }
                
                auto task = std::make_shared<ComputationTask>(i, data);
                task->setEstimatedTime(0.5);
                master.addTask(task);
            }
            
            std::cout << "Distributing tasks to workers...\n";
            master.distributeTasks();
            
            std::cout << "Monitoring workers and collecting results...\n";
            master.collectResults();
            
            std::cout << "\n===== Execution Complete =====\n";
            master.displayStatistics();
            
        } else {
            // Worker node
            WorkerNode worker(world_size, rank);
            
            std::cout << "Worker " << rank << " ready and waiting for tasks...\n";
            
            // Run worker loop
            worker.run();
            
            std::cout << "Worker " << rank << " finished execution\n";
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Process " << rank << " encountered error: " << e.what() << std::endl;
        MPI_Abort(MPI_COMM_WORLD, 1);
    }
    
    // Finalize MPI
    MPI_Finalize();
    return 0;
}

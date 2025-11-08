#include "master_node.h"
#include <iostream>
#include <algorithm>
#include <chrono>

namespace distributed {

MasterNode::MasterNode(int world_size, int rank)
    : world_size_(world_size),
      rank_(rank),
      total_execution_time_(0.0),
      completed_tasks_(0),
      failed_tasks_(0),
      retried_tasks_(0) {
    
    // Initialize worker status (rank 0 is master, so we have world_size - 1 workers)
    worker_status_.resize(world_size_, 0);
    worker_load_.resize(world_size_, 0.0);
    worker_status_[0] = -1; // Master is not a worker
    
    // Create fault manager with default settings
    fault_manager_ = std::make_shared<FaultManager>(3, 10.0);
    
    // Create default load balancer (Round Robin)
    load_balancer_ = std::make_shared<RoundRobinBalancer>(world_size_ - 1);
}

MasterNode::~MasterNode() {
    // Cleanup
}

void MasterNode::addTask(std::shared_ptr<Task> task) {
    task_queue_.push(task);
}

void MasterNode::distributeTasks() {
    auto start_time = std::chrono::high_resolution_clock::now();
    
    while (!task_queue_.empty()) {
        auto task = task_queue_.front();
        task_queue_.pop();
        
        // Get worker assignment from load balancer
        int worker_rank = load_balancer_->assignTask(task) + 1; // +1 because rank 0 is master
        
        // Check if worker is healthy
        if (!fault_manager_->checkNodeHealth(worker_rank)) {
            std::cout << "Worker " << worker_rank << " is unhealthy, reassigning task...\n";
            task_queue_.push(task); // Re-queue the task
            continue;
        }
        
        // Send task to worker
        sendTask(worker_rank, *task);
        assigned_tasks_.push_back(task);
        worker_status_[worker_rank] = 1; // Mark as busy
        
        std::cout << "Task " << task->getId() << " assigned to Worker " << worker_rank << std::endl;
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end_time - start_time;
    std::cout << "Task distribution completed in " << elapsed.count() << " seconds\n";
}

void MasterNode::collectResults() {
    int tasks_to_collect = assigned_tasks_.size();
    int collected = 0;
    
    while (collected < tasks_to_collect) {
        MPI_Status status;
        int flag;
        
        // Check for incoming results from any worker
        MPI_Iprobe(MPI_ANY_SOURCE, MPI_ANY_TAG, MPI_COMM_WORLD, &flag, &status);
        
        if (flag) {
            int worker_rank = status.MPI_SOURCE;
            Result result = receiveResult(worker_rank);
            
            if (result.getStatus() == ResultStatus::SUCCESS) {
                results_.push_back(result);
                completed_tasks_++;
                worker_status_[worker_rank] = 0; // Mark as idle
                
                std::cout << "Received result for Task " << result.getTaskId() 
                          << " from Worker " << worker_rank 
                          << " (execution time: " << result.getExecutionTime() << "s)\n";
            } else {
                // Handle task failure
                std::cout << "Task " << result.getTaskId() << " failed on Worker " 
                          << worker_rank << ": " << result.getErrorMessage() << std::endl;
                
                // Find the failed task
                auto it = std::find_if(assigned_tasks_.begin(), assigned_tasks_.end(),
                    [&result](const std::shared_ptr<Task>& t) {
                        return t->getId() == result.getTaskId();
                    });
                
                if (it != assigned_tasks_.end()) {
                    if (fault_manager_->shouldRetry((*it)->getId())) {
                        fault_manager_->markTaskForRetry(*it);
                        reassignTask(*it);
                        retried_tasks_++;
                        continue; // Don't increment collected yet
                    } else {
                        failed_tasks_++;
                    }
                }
            }
            
            collected++;
        }
        
        // Monitor workers for failures
        monitorWorkers();
    }
}

void MasterNode::sendTask(int worker_rank, const Task& task) {
    auto buffer = task.serialize();
    int buffer_size = buffer.size();
    
    // Send buffer size first
    MPI_Send(&buffer_size, 1, MPI_INT, worker_rank, 0, MPI_COMM_WORLD);
    
    // Send serialized task
    MPI_Send(buffer.data(), buffer_size, MPI_CHAR, worker_rank, 1, MPI_COMM_WORLD);
}

Result MasterNode::receiveResult(int worker_rank) {
    int buffer_size;
    MPI_Recv(&buffer_size, 1, MPI_INT, worker_rank, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    
    std::vector<char> buffer(buffer_size);
    MPI_Recv(buffer.data(), buffer_size, MPI_CHAR, worker_rank, 3, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    
    Result result(0, worker_rank);
    result.deserialize(buffer);
    
    return result;
}

void MasterNode::monitorWorkers() {
    auto failed_nodes = fault_manager_->detectFailedNodes();
    
    for (int failed_rank : failed_nodes) {
        if (failed_rank > 0 && failed_rank < world_size_) {
            handleWorkerFailure(failed_rank);
        }
    }
}

void MasterNode::handleWorkerFailure(int worker_rank) {
    std::cout << "Detected failure of Worker " << worker_rank << std::endl;
    
    worker_status_[worker_rank] = -1; // Mark as failed
    load_balancer_->setWorkerStatus(worker_rank - 1, false);
    
    // Reassign tasks from failed worker
    fault_manager_->redistributeTasksFromFailedNode(worker_rank);
    auto tasks_to_retry = fault_manager_->getTasksToRetry();
    
    for (auto& task : tasks_to_retry) {
        reassignTask(task);
    }
}

void MasterNode::reassignTask(std::shared_ptr<Task> task) {
    task->incrementRetryCount();
    fault_manager_->incrementRetryCount(task->getId());
    
    std::cout << "Reassigning Task " << task->getId() 
              << " (retry #" << task->getRetryCount() << ")\n";
    
    task_queue_.push(task);
}

void MasterNode::setLoadBalancer(std::shared_ptr<LoadBalancer> balancer) {
    load_balancer_ = balancer;
}

std::vector<Result> MasterNode::getResults() const {
    return results_;
}

void MasterNode::displayStatistics() const {
    std::cout << "\n===== Execution Statistics =====\n";
    std::cout << "Total Tasks: " << assigned_tasks_.size() << std::endl;
    std::cout << "Completed: " << completed_tasks_ << std::endl;
    std::cout << "Failed: " << failed_tasks_ << std::endl;
    std::cout << "Retried: " << retried_tasks_ << std::endl;
    std::cout << "Success Rate: " 
              << (100.0 * completed_tasks_ / assigned_tasks_.size()) << "%\n";
    
    double total_time = 0.0;
    for (const auto& result : results_) {
        total_time += result.getExecutionTime();
    }
    std::cout << "Total Execution Time: " << total_time << " seconds\n";
    std::cout << "Average Task Time: " << (total_time / results_.size()) << " seconds\n";
    std::cout << "===============================\n";
}

} // namespace distributed

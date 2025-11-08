#include "worker_node.h"
#include <iostream>
#include <chrono>
#include <thread>

namespace distributed {

WorkerNode::WorkerNode(int world_size, int rank)
    : world_size_(world_size),
      rank_(rank),
      execution_time_(0.0),
      tasks_completed_(0),
      current_load_(0.0) {
    
    checkpoint_manager_ = std::make_shared<CheckpointManager>("./checkpoints");
}

WorkerNode::~WorkerNode() {
    // Cleanup
}

void WorkerNode::run() {
    bool running = true;
    
    while (running) {
        // Try to receive a task
        Task received_task = receiveTask();
        
        if (received_task.getId() == -1) {
            // Termination signal received
            running = false;
            break;
        }
        
        // Execute the task
        auto start = std::chrono::high_resolution_clock::now();
        Result result = executeTask(received_task);
        auto end = std::chrono::high_resolution_clock::now();
        
        std::chrono::duration<double> elapsed = end - start;
        result.setExecutionTime(elapsed.count());
        
        // Send result back to master
        sendResult(result);
        
        tasks_completed_++;
        execution_time_ += elapsed.count();
        
        // Send heartbeat
        sendHeartbeat();
    }
}

Result WorkerNode::executeTask(const Task& task) {
    Result result(task.getId(), rank_);
    
    try {
        // Validate task
        if (!validateTask(task)) {
            result.setStatus(ResultStatus::FAILURE);
            result.setErrorMessage("Task validation failed");
            return result;
        }
        
        // Execute the task
        std::vector<double> output = task.execute();
        
        // Set result data
        result.setData(output);
        result.setStatus(ResultStatus::SUCCESS);
        
        std::cout << "Worker " << rank_ << " completed Task " << task.getId() << std::endl;
        
    } catch (const std::exception& e) {
        result.setStatus(ResultStatus::FAILURE);
        result.setErrorMessage(std::string("Execution error: ") + e.what());
        std::cerr << "Worker " << rank_ << " failed Task " << task.getId() 
                  << ": " << e.what() << std::endl;
    }
    
    return result;
}

Task WorkerNode::receiveTask() {
    int buffer_size;
    MPI_Status status;
    
    // Receive buffer size
    MPI_Recv(&buffer_size, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, &status);
    
    // Receive serialized task
    std::vector<char> buffer(buffer_size);
    MPI_Recv(buffer.data(), buffer_size, MPI_CHAR, 0, 1, MPI_COMM_WORLD, &status);
    
    // Deserialize task
    ComputationTask task(0, {});
    task.deserialize(buffer);
    
    return task;
}

void WorkerNode::sendResult(const Result& result) {
    auto buffer = result.serialize();
    int buffer_size = buffer.size();
    
    // Send buffer size
    MPI_Send(&buffer_size, 1, MPI_INT, 0, 2, MPI_COMM_WORLD);
    
    // Send serialized result
    MPI_Send(buffer.data(), buffer_size, MPI_CHAR, 0, 3, MPI_COMM_WORLD);
}

void WorkerNode::sendHeartbeat() {
    // Simple heartbeat mechanism
    double load = getLoadMetric();
    MPI_Send(&load, 1, MPI_DOUBLE, 0, 99, MPI_COMM_WORLD);
}

double WorkerNode::getLoadMetric() const {
    // Simple load metric: average execution time
    if (tasks_completed_ == 0) return 0.0;
    return execution_time_ / tasks_completed_;
}

bool WorkerNode::validateTask(const Task& task) {
    // Basic validation
    return task.getId() >= 0 && !task.getData().empty();
}

void WorkerNode::saveCheckpoint(const Task& task, const std::string& state) {
    Checkpoint checkpoint;
    checkpoint.task_id = task.getId();
    checkpoint.worker_rank = rank_;
    checkpoint.state_data = state;
    checkpoint.timestamp = std::chrono::system_clock::now();
    
    checkpoint_manager_->saveCheckpoint(checkpoint);
}

bool WorkerNode::loadCheckpoint(Task& task, std::string& state) {
    Checkpoint checkpoint;
    if (checkpoint_manager_->loadCheckpoint(task.getId(), checkpoint)) {
        state = checkpoint.state_data;
        return true;
    }
    return false;
}

} // namespace distributed

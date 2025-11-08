#include "fault_manager.h"
#include <algorithm>

namespace distributed {

FaultManager::FaultManager(int max_retries, double timeout_seconds)
    : max_retries_(max_retries),
      timeout_seconds_(timeout_seconds) {
}

bool FaultManager::checkNodeHealth(int worker_rank) {
    // Check if node has failed
    auto it = node_status_.find(worker_rank);
    if (it != node_status_.end() && !it->second) {
        return false;
    }
    
    // Check for timeout
    if (isTimeout(worker_rank)) {
        recordFailure(worker_rank, FailureType::TIMEOUT, "Node heartbeat timeout");
        node_status_[worker_rank] = false;
        return false;
    }
    
    return true;
}

void FaultManager::updateHeartbeat(int worker_rank) {
    last_heartbeat_[worker_rank] = std::chrono::system_clock::now();
    node_status_[worker_rank] = true;
}

std::vector<int> FaultManager::detectFailedNodes() {
    std::vector<int> failed_nodes;
    
    for (const auto& [rank, status] : node_status_) {
        if (!status || isTimeout(rank)) {
            failed_nodes.push_back(rank);
        }
    }
    
    return failed_nodes;
}

void FaultManager::recordFailure(int worker_rank, FailureType type, const std::string& desc) {
    FailureEvent event;
    event.worker_rank = worker_rank;
    event.type = type;
    event.timestamp = std::chrono::system_clock::now();
    event.description = desc;
    
    failure_history_.push_back(event);
    node_status_[worker_rank] = false;
}

bool FaultManager::shouldRetry(int task_id) const {
    auto it = task_retry_count_.find(task_id);
    if (it == task_retry_count_.end()) {
        return true; // First attempt
    }
    return it->second < max_retries_;
}

int FaultManager::getRetryCount(int task_id) const {
    auto it = task_retry_count_.find(task_id);
    return (it != task_retry_count_.end()) ? it->second : 0;
}

void FaultManager::incrementRetryCount(int task_id) {
    task_retry_count_[task_id]++;
}

void FaultManager::markTaskForRetry(std::shared_ptr<Task> task) {
    retry_queue_.push_back(task);
}

std::vector<std::shared_ptr<Task>> FaultManager::getTasksToRetry() {
    return retry_queue_;
}

void FaultManager::clearRetryQueue() {
    retry_queue_.clear();
}

void FaultManager::initiateNodeRecovery(int worker_rank) {
    // Reset node status
    node_status_[worker_rank] = true;
    last_heartbeat_[worker_rank] = std::chrono::system_clock::now();
}

void FaultManager::redistributeTasksFromFailedNode(int worker_rank) {
    // This method would be called to move tasks from a failed node
    // The actual task list would come from the master node
}

int FaultManager::getActiveNodes() const {
    int count = 0;
    for (const auto& [rank, status] : node_status_) {
        if (status) count++;
    }
    return count;
}

bool FaultManager::isTimeout(int worker_rank) const {
    auto it = last_heartbeat_.find(worker_rank);
    if (it == last_heartbeat_.end()) {
        return false; // No heartbeat received yet
    }
    
    return getTimeSinceLastHeartbeat(worker_rank) > timeout_seconds_;
}

double FaultManager::getTimeSinceLastHeartbeat(int worker_rank) const {
    auto it = last_heartbeat_.find(worker_rank);
    if (it == last_heartbeat_.end()) {
        return 0.0;
    }
    
    auto now = std::chrono::system_clock::now();
    std::chrono::duration<double> elapsed = now - it->second;
    return elapsed.count();
}

} // namespace distributed

#ifndef FAULT_MANAGER_H
#define FAULT_MANAGER_H

#include <mpi.h>
#include <vector>
#include <map>
#include <chrono>
#include <memory>
#include "task.h"

namespace distributed {

enum class FailureType {
    NODE_FAILURE,
    NETWORK_FAILURE,
    TIMEOUT,
    TASK_FAILURE
};

struct FailureEvent {
    int worker_rank;
    FailureType type;
    std::chrono::system_clock::time_point timestamp;
    std::string description;
};

class FaultManager {
public:
    FaultManager(int max_retries, double timeout_seconds);
    ~FaultManager() = default;
    
    // Node monitoring
    bool checkNodeHealth(int worker_rank);
    void updateHeartbeat(int worker_rank);
    std::vector<int> detectFailedNodes();
    
    // Failure handling
    void recordFailure(int worker_rank, FailureType type, const std::string& desc);
    bool shouldRetry(int task_id) const;
    int getRetryCount(int task_id) const;
    void incrementRetryCount(int task_id);
    
    // Task reassignment
    void markTaskForRetry(std::shared_ptr<Task> task);
    std::vector<std::shared_ptr<Task>> getTasksToRetry();
    void clearRetryQueue();
    
    // Recovery strategies
    void initiateNodeRecovery(int worker_rank);
    void redistributeTasksFromFailedNode(int worker_rank);
    
    // Configuration
    void setMaxRetries(int max_retries) { max_retries_ = max_retries; }
    void setTimeout(double seconds) { timeout_seconds_ = seconds; }
    
    // Statistics
    int getTotalFailures() const { return failure_history_.size(); }
    int getActiveNodes() const;
    std::vector<FailureEvent> getFailureHistory() const { return failure_history_; }

private:
    int max_retries_;
    double timeout_seconds_;
    
    // Node tracking
    std::map<int, std::chrono::system_clock::time_point> last_heartbeat_;
    std::map<int, bool> node_status_;  // true: healthy, false: failed
    
    // Task retry tracking
    std::map<int, int> task_retry_count_;
    std::vector<std::shared_ptr<Task>> retry_queue_;
    
    // Failure history
    std::vector<FailureEvent> failure_history_;
    
    // Helper methods
    bool isTimeout(int worker_rank) const;
    double getTimeSinceLastHeartbeat(int worker_rank) const;
};

} // namespace distributed

#endif // FAULT_MANAGER_H

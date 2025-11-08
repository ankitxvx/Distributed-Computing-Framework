#ifndef MASTER_NODE_H
#define MASTER_NODE_H

#include <mpi.h>
#include <vector>
#include <queue>
#include <memory>
#include "task.h"
#include "result.h"
#include "load_balancer.h"
#include "fault_manager.h"

namespace distributed {

class MasterNode {
public:
    MasterNode(int world_size, int rank);
    ~MasterNode();

    // Task management
    void addTask(std::shared_ptr<Task> task);
    void distributeTasks();
    void collectResults();
    
    // Load balancing
    void setLoadBalancer(std::shared_ptr<LoadBalancer> balancer);
    void rebalanceLoad();
    
    // Fault tolerance
    void monitorWorkers();
    void handleWorkerFailure(int worker_rank);
    void reassignTask(std::shared_ptr<Task> task);
    
    // Results
    std::vector<Result> getResults() const;
    void displayStatistics() const;

private:
    int world_size_;
    int rank_;
    
    std::queue<std::shared_ptr<Task>> task_queue_;
    std::vector<std::shared_ptr<Task>> assigned_tasks_;
    std::vector<Result> results_;
    
    std::shared_ptr<LoadBalancer> load_balancer_;
    std::shared_ptr<FaultManager> fault_manager_;
    
    std::vector<int> worker_status_;  // 0: idle, 1: busy, -1: failed
    std::vector<double> worker_load_;
    
    // MPI communication
    void sendTask(int worker_rank, const Task& task);
    Result receiveResult(int worker_rank);
    bool checkWorkerStatus(int worker_rank);
    
    // Statistics
    double total_execution_time_;
    int completed_tasks_;
    int failed_tasks_;
    int retried_tasks_;
};

} // namespace distributed

#endif // MASTER_NODE_H

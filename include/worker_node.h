#ifndef WORKER_NODE_H
#define WORKER_NODE_H

#include <mpi.h>
#include <memory>
#include "task.h"
#include "result.h"
#include "checkpoint_manager.h"

namespace distributed {

class WorkerNode {
public:
    WorkerNode(int world_size, int rank);
    ~WorkerNode();

    // Main worker loop
    void run();
    
    // Task execution
    Result executeTask(const Task& task);
    
    // Checkpoint and recovery
    void saveCheckpoint(const Task& task, const std::string& state);
    bool loadCheckpoint(Task& task, std::string& state);
    
    // Health monitoring
    void sendHeartbeat();
    double getLoadMetric() const;

private:
    int world_size_;
    int rank_;
    
    std::shared_ptr<CheckpointManager> checkpoint_manager_;
    
    // Performance metrics
    double execution_time_;
    int tasks_completed_;
    double current_load_;
    
    // MPI communication
    Task receiveTask();
    void sendResult(const Result& result);
    void reportStatus();
    
    // Task processing
    void preprocessTask(Task& task);
    void postprocessTask(Result& result);
    bool validateTask(const Task& task);
};

} // namespace distributed

#endif // WORKER_NODE_H

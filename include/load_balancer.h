#ifndef LOAD_BALANCER_H
#define LOAD_BALANCER_H

#include <vector>
#include <queue>
#include <memory>
#include "task.h"

namespace distributed {

enum class BalancingStrategy {
    ROUND_ROBIN,
    LEAST_LOADED,
    WORK_STEALING,
    DYNAMIC_WEIGHTED
};

class LoadBalancer {
public:
    LoadBalancer(int num_workers, BalancingStrategy strategy);
    virtual ~LoadBalancer() = default;
    
    // Task assignment
    virtual int assignTask(std::shared_ptr<Task> task) = 0;
    
    // Load monitoring
    void updateWorkerLoad(int worker_id, double load);
    double getWorkerLoad(int worker_id) const;
    std::vector<double> getAllLoads() const;
    
    // Rebalancing
    virtual bool needsRebalancing() const;
    virtual std::vector<std::pair<int, int>> generateRebalancingPlan();
    
    // Worker management
    void setWorkerStatus(int worker_id, bool active);
    bool isWorkerActive(int worker_id) const;
    int getActiveWorkerCount() const;
    
    // Statistics
    double getLoadImbalance() const;
    double getAverageLoad() const;

protected:
    int num_workers_;
    BalancingStrategy strategy_;
    std::vector<double> worker_loads_;
    std::vector<bool> worker_active_;
    std::vector<int> tasks_assigned_;
    
    double imbalance_threshold_;
};

// Round-robin load balancer
class RoundRobinBalancer : public LoadBalancer {
public:
    RoundRobinBalancer(int num_workers);
    int assignTask(std::shared_ptr<Task> task) override;

private:
    int current_worker_;
};

// Least loaded balancer
class LeastLoadedBalancer : public LoadBalancer {
public:
    LeastLoadedBalancer(int num_workers);
    int assignTask(std::shared_ptr<Task> task) override;
};

// Work stealing balancer
class WorkStealingBalancer : public LoadBalancer {
public:
    WorkStealingBalancer(int num_workers);
    int assignTask(std::shared_ptr<Task> task) override;
    
    // Work stealing specific methods
    bool shouldSteal(int worker_id) const;
    int findVictim(int thief_id) const;
    std::shared_ptr<Task> stealTask(int victim_id);
    
private:
    std::vector<std::queue<std::shared_ptr<Task>>> worker_queues_;
    double steal_threshold_;
};

// Dynamic weighted balancer
class DynamicWeightedBalancer : public LoadBalancer {
public:
    DynamicWeightedBalancer(int num_workers, const std::vector<double>& weights);
    int assignTask(std::shared_ptr<Task> task) override;
    
    void updateWeights(const std::vector<double>& new_weights);

private:
    std::vector<double> worker_weights_;
    std::vector<double> normalized_weights_;
    
    void normalizeWeights();
};

} // namespace distributed

#endif // LOAD_BALANCER_H

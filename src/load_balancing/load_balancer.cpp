#include "load_balancer.h"
#include <algorithm>
#include <numeric>
#include <limits>

namespace distributed {

// LoadBalancer base class
LoadBalancer::LoadBalancer(int num_workers, BalancingStrategy strategy)
    : num_workers_(num_workers),
      strategy_(strategy),
      imbalance_threshold_(0.2) {
    
    worker_loads_.resize(num_workers, 0.0);
    worker_active_.resize(num_workers, true);
    tasks_assigned_.resize(num_workers, 0);
}

void LoadBalancer::updateWorkerLoad(int worker_id, double load) {
    if (worker_id >= 0 && worker_id < num_workers_) {
        worker_loads_[worker_id] = load;
    }
}

double LoadBalancer::getWorkerLoad(int worker_id) const {
    if (worker_id >= 0 && worker_id < num_workers_) {
        return worker_loads_[worker_id];
    }
    return 0.0;
}

std::vector<double> LoadBalancer::getAllLoads() const {
    return worker_loads_;
}

void LoadBalancer::setWorkerStatus(int worker_id, bool active) {
    if (worker_id >= 0 && worker_id < num_workers_) {
        worker_active_[worker_id] = active;
    }
}

bool LoadBalancer::isWorkerActive(int worker_id) const {
    if (worker_id >= 0 && worker_id < num_workers_) {
        return worker_active_[worker_id];
    }
    return false;
}

int LoadBalancer::getActiveWorkerCount() const {
    return std::count(worker_active_.begin(), worker_active_.end(), true);
}

double LoadBalancer::getLoadImbalance() const {
    if (worker_loads_.empty()) return 0.0;
    
    double max_load = *std::max_element(worker_loads_.begin(), worker_loads_.end());
    double min_load = *std::min_element(worker_loads_.begin(), worker_loads_.end());
    double avg_load = getAverageLoad();
    
    if (avg_load == 0.0) return 0.0;
    
    return (max_load - min_load) / avg_load;
}

double LoadBalancer::getAverageLoad() const {
    if (worker_loads_.empty()) return 0.0;
    
    double sum = std::accumulate(worker_loads_.begin(), worker_loads_.end(), 0.0);
    return sum / worker_loads_.size();
}

bool LoadBalancer::needsRebalancing() const {
    return getLoadImbalance() > imbalance_threshold_;
}

std::vector<std::pair<int, int>> LoadBalancer::generateRebalancingPlan() {
    std::vector<std::pair<int, int>> plan;
    // Default implementation: no rebalancing
    return plan;
}

// RoundRobinBalancer
RoundRobinBalancer::RoundRobinBalancer(int num_workers)
    : LoadBalancer(num_workers, BalancingStrategy::ROUND_ROBIN),
      current_worker_(0) {
}

int RoundRobinBalancer::assignTask(std::shared_ptr<Task> task) {
    int attempts = 0;
    
    // Find next active worker
    while (attempts < num_workers_) {
        if (worker_active_[current_worker_]) {
            int assigned = current_worker_;
            current_worker_ = (current_worker_ + 1) % num_workers_;
            tasks_assigned_[assigned]++;
            return assigned;
        }
        current_worker_ = (current_worker_ + 1) % num_workers_;
        attempts++;
    }
    
    return 0; // Default to first worker if all failed
}

// LeastLoadedBalancer
LeastLoadedBalancer::LeastLoadedBalancer(int num_workers)
    : LoadBalancer(num_workers, BalancingStrategy::LEAST_LOADED) {
}

int LeastLoadedBalancer::assignTask(std::shared_ptr<Task> task) {
    int best_worker = -1;
    double min_load = std::numeric_limits<double>::max();
    
    for (int i = 0; i < num_workers_; i++) {
        if (worker_active_[i] && worker_loads_[i] < min_load) {
            min_load = worker_loads_[i];
            best_worker = i;
        }
    }
    
    if (best_worker == -1) {
        best_worker = 0; // Default
    }
    
    worker_loads_[best_worker] += task->getEstimatedTime();
    tasks_assigned_[best_worker]++;
    
    return best_worker;
}

// WorkStealingBalancer
WorkStealingBalancer::WorkStealingBalancer(int num_workers)
    : LoadBalancer(num_workers, BalancingStrategy::WORK_STEALING),
      steal_threshold_(2.0) {
    
    worker_queues_.resize(num_workers);
}

int WorkStealingBalancer::assignTask(std::shared_ptr<Task> task) {
    // Find least loaded worker
    int best_worker = 0;
    double min_load = worker_loads_[0];
    
    for (int i = 1; i < num_workers_; i++) {
        if (worker_active_[i] && worker_loads_[i] < min_load) {
            min_load = worker_loads_[i];
            best_worker = i;
        }
    }
    
    worker_queues_[best_worker].push(task);
    worker_loads_[best_worker] += task->getEstimatedTime();
    tasks_assigned_[best_worker]++;
    
    return best_worker;
}

bool WorkStealingBalancer::shouldSteal(int worker_id) const {
    if (worker_id < 0 || worker_id >= num_workers_) return false;
    
    double avg_load = getAverageLoad();
    return worker_loads_[worker_id] < (avg_load / steal_threshold_);
}

int WorkStealingBalancer::findVictim(int thief_id) const {
    int victim = -1;
    double max_load = 0.0;
    
    for (int i = 0; i < num_workers_; i++) {
        if (i != thief_id && worker_active_[i] && 
            worker_loads_[i] > max_load && !worker_queues_[i].empty()) {
            max_load = worker_loads_[i];
            victim = i;
        }
    }
    
    return victim;
}

std::shared_ptr<Task> WorkStealingBalancer::stealTask(int victim_id) {
    if (victim_id >= 0 && victim_id < num_workers_ && !worker_queues_[victim_id].empty()) {
        auto task = worker_queues_[victim_id].front();
        worker_queues_[victim_id].pop();
        worker_loads_[victim_id] -= task->getEstimatedTime();
        return task;
    }
    return nullptr;
}

// DynamicWeightedBalancer
DynamicWeightedBalancer::DynamicWeightedBalancer(int num_workers, 
                                                 const std::vector<double>& weights)
    : LoadBalancer(num_workers, BalancingStrategy::DYNAMIC_WEIGHTED),
      worker_weights_(weights) {
    
    normalizeWeights();
}

int DynamicWeightedBalancer::assignTask(std::shared_ptr<Task> task) {
    int best_worker = -1;
    double min_weighted_load = std::numeric_limits<double>::max();
    
    for (int i = 0; i < num_workers_; i++) {
        if (worker_active_[i]) {
            double weighted_load = worker_loads_[i] / normalized_weights_[i];
            if (weighted_load < min_weighted_load) {
                min_weighted_load = weighted_load;
                best_worker = i;
            }
        }
    }
    
    if (best_worker == -1) {
        best_worker = 0;
    }
    
    worker_loads_[best_worker] += task->getEstimatedTime();
    tasks_assigned_[best_worker]++;
    
    return best_worker;
}

void DynamicWeightedBalancer::updateWeights(const std::vector<double>& new_weights) {
    worker_weights_ = new_weights;
    normalizeWeights();
}

void DynamicWeightedBalancer::normalizeWeights() {
    double sum = std::accumulate(worker_weights_.begin(), worker_weights_.end(), 0.0);
    
    normalized_weights_.resize(worker_weights_.size());
    for (size_t i = 0; i < worker_weights_.size(); i++) {
        normalized_weights_[i] = (sum > 0) ? worker_weights_[i] / sum : 1.0 / worker_weights_.size();
    }
}

} // namespace distributed

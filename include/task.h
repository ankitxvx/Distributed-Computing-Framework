#ifndef TASK_H
#define TASK_H

#include <string>
#include <vector>
#include <memory>

namespace distributed {

enum class TaskType {
    COMPUTATION,
    MAP,
    REDUCE,
    CUSTOM
};

class Task {
public:
    Task(int id, TaskType type);
    virtual ~Task() = default;

    // Getters
    int getId() const { return id_; }
    TaskType getType() const { return type_; }
    const std::vector<double>& getData() const { return data_; }
    int getRetryCount() const { return retry_count_; }
    double getEstimatedTime() const { return estimated_time_; }
    
    // Setters
    void setData(const std::vector<double>& data) { data_ = data; }
    void setEstimatedTime(double time) { estimated_time_ = time; }
    void incrementRetryCount() { retry_count_++; }
    
    // Serialization for MPI
    virtual std::vector<char> serialize() const;
    virtual void deserialize(const std::vector<char>& buffer);
    
    // Task execution interface
    virtual std::vector<double> execute() const = 0;
    
    // Task partitioning
    virtual std::vector<std::shared_ptr<Task>> partition(int num_parts) const;

protected:
    int id_;
    TaskType type_;
    std::vector<double> data_;
    int retry_count_;
    double estimated_time_;
    int assigned_worker_;
};

// Concrete task implementations
class ComputationTask : public Task {
public:
    ComputationTask(int id, const std::vector<double>& data);
    std::vector<double> execute() const override;
};

class MapTask : public Task {
public:
    MapTask(int id, const std::vector<double>& data);
    std::vector<double> execute() const override;
};

class ReduceTask : public Task {
public:
    ReduceTask(int id, const std::vector<double>& data);
    std::vector<double> execute() const override;
};

} // namespace distributed

#endif // TASK_H

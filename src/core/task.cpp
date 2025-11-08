#include "task.h"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <cstring>

namespace distributed {

// Task base class implementation
Task::Task(int id, TaskType type)
    : id_(id), type_(type), retry_count_(0), estimated_time_(1.0), assigned_worker_(-1) {
}

std::vector<char> Task::serialize() const {
    std::vector<char> buffer;
    
    // Serialize basic fields
    buffer.insert(buffer.end(), reinterpret_cast<const char*>(&id_), 
                  reinterpret_cast<const char*>(&id_) + sizeof(id_));
    
    int type_int = static_cast<int>(type_);
    buffer.insert(buffer.end(), reinterpret_cast<const char*>(&type_int),
                  reinterpret_cast<const char*>(&type_int) + sizeof(type_int));
    
    buffer.insert(buffer.end(), reinterpret_cast<const char*>(&retry_count_),
                  reinterpret_cast<const char*>(&retry_count_) + sizeof(retry_count_));
    
    buffer.insert(buffer.end(), reinterpret_cast<const char*>(&estimated_time_),
                  reinterpret_cast<const char*>(&estimated_time_) + sizeof(estimated_time_));
    
    // Serialize data vector
    size_t data_size = data_.size();
    buffer.insert(buffer.end(), reinterpret_cast<const char*>(&data_size),
                  reinterpret_cast<const char*>(&data_size) + sizeof(data_size));
    
    for (double val : data_) {
        buffer.insert(buffer.end(), reinterpret_cast<const char*>(&val),
                      reinterpret_cast<const char*>(&val) + sizeof(val));
    }
    
    return buffer;
}

void Task::deserialize(const std::vector<char>& buffer) {
    size_t offset = 0;
    
    // Deserialize basic fields
    std::memcpy(&id_, buffer.data() + offset, sizeof(id_));
    offset += sizeof(id_);
    
    int type_int;
    std::memcpy(&type_int, buffer.data() + offset, sizeof(type_int));
    type_ = static_cast<TaskType>(type_int);
    offset += sizeof(type_int);
    
    std::memcpy(&retry_count_, buffer.data() + offset, sizeof(retry_count_));
    offset += sizeof(retry_count_);
    
    std::memcpy(&estimated_time_, buffer.data() + offset, sizeof(estimated_time_));
    offset += sizeof(estimated_time_);
    
    // Deserialize data vector
    size_t data_size;
    std::memcpy(&data_size, buffer.data() + offset, sizeof(data_size));
    offset += sizeof(data_size);
    
    data_.resize(data_size);
    for (size_t i = 0; i < data_size; i++) {
        std::memcpy(&data_[i], buffer.data() + offset, sizeof(double));
        offset += sizeof(double);
    }
}

std::vector<std::shared_ptr<Task>> Task::partition(int num_parts) const {
    // Default implementation: simple block partitioning
    std::vector<std::shared_ptr<Task>> partitions;
    size_t chunk_size = (data_.size() + num_parts - 1) / num_parts;
    
    for (int i = 0; i < num_parts; i++) {
        size_t start = i * chunk_size;
        size_t end = std::min(start + chunk_size, data_.size());
        
        if (start < data_.size()) {
            std::vector<double> partition_data(data_.begin() + start, data_.begin() + end);
            auto task = std::make_shared<ComputationTask>(id_ * 1000 + i, partition_data);
            partitions.push_back(task);
        }
    }
    
    return partitions;
}

// ComputationTask implementation
ComputationTask::ComputationTask(int id, const std::vector<double>& data)
    : Task(id, TaskType::COMPUTATION) {
    data_ = data;
}

std::vector<double> ComputationTask::execute() const {
    std::vector<double> result;
    
    // Example computation: calculate statistics
    if (data_.empty()) {
        return result;
    }
    
    // Mean
    double sum = std::accumulate(data_.begin(), data_.end(), 0.0);
    double mean = sum / data_.size();
    result.push_back(mean);
    
    // Variance
    double sq_sum = std::inner_product(data_.begin(), data_.end(), data_.begin(), 0.0);
    double variance = sq_sum / data_.size() - mean * mean;
    result.push_back(variance);
    
    // Standard deviation
    result.push_back(std::sqrt(variance));
    
    // Min and Max
    result.push_back(*std::min_element(data_.begin(), data_.end()));
    result.push_back(*std::max_element(data_.begin(), data_.end()));
    
    return result;
}

// MapTask implementation
MapTask::MapTask(int id, const std::vector<double>& data)
    : Task(id, TaskType::MAP) {
    data_ = data;
}

std::vector<double> MapTask::execute() const {
    std::vector<double> result;
    
    // Apply transformation to each element
    for (double val : data_) {
        result.push_back(val * val); // Square each element
    }
    
    return result;
}

// ReduceTask implementation
ReduceTask::ReduceTask(int id, const std::vector<double>& data)
    : Task(id, TaskType::REDUCE) {
    data_ = data;
}

std::vector<double> ReduceTask::execute() const {
    std::vector<double> result;
    
    // Reduce operation: sum all elements
    double sum = std::accumulate(data_.begin(), data_.end(), 0.0);
    result.push_back(sum);
    
    return result;
}

} // namespace distributed

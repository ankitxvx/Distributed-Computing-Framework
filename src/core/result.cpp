#include "result.h"
#include <cstring>

namespace distributed {

Result::Result(int task_id, int worker_rank)
    : task_id_(task_id),
      worker_rank_(worker_rank),
      status_(ResultStatus::SUCCESS),
      execution_time_(0.0),
      timestamp_(std::chrono::system_clock::now()) {
}

std::vector<char> Result::serialize() const {
    std::vector<char> buffer;
    
    // Serialize task_id
    buffer.insert(buffer.end(), reinterpret_cast<const char*>(&task_id_),
                  reinterpret_cast<const char*>(&task_id_) + sizeof(task_id_));
    
    // Serialize worker_rank
    buffer.insert(buffer.end(), reinterpret_cast<const char*>(&worker_rank_),
                  reinterpret_cast<const char*>(&worker_rank_) + sizeof(worker_rank_));
    
    // Serialize status
    int status_int = static_cast<int>(status_);
    buffer.insert(buffer.end(), reinterpret_cast<const char*>(&status_int),
                  reinterpret_cast<const char*>(&status_int) + sizeof(status_int));
    
    // Serialize execution_time
    buffer.insert(buffer.end(), reinterpret_cast<const char*>(&execution_time_),
                  reinterpret_cast<const char*>(&execution_time_) + sizeof(execution_time_));
    
    // Serialize data vector
    size_t data_size = data_.size();
    buffer.insert(buffer.end(), reinterpret_cast<const char*>(&data_size),
                  reinterpret_cast<const char*>(&data_size) + sizeof(data_size));
    
    for (double val : data_) {
        buffer.insert(buffer.end(), reinterpret_cast<const char*>(&val),
                      reinterpret_cast<const char*>(&val) + sizeof(val));
    }
    
    // Serialize error message
    size_t msg_size = error_message_.size();
    buffer.insert(buffer.end(), reinterpret_cast<const char*>(&msg_size),
                  reinterpret_cast<const char*>(&msg_size) + sizeof(msg_size));
    buffer.insert(buffer.end(), error_message_.begin(), error_message_.end());
    
    return buffer;
}

void Result::deserialize(const std::vector<char>& buffer) {
    size_t offset = 0;
    
    // Deserialize task_id
    std::memcpy(&task_id_, buffer.data() + offset, sizeof(task_id_));
    offset += sizeof(task_id_);
    
    // Deserialize worker_rank
    std::memcpy(&worker_rank_, buffer.data() + offset, sizeof(worker_rank_));
    offset += sizeof(worker_rank_);
    
    // Deserialize status
    int status_int;
    std::memcpy(&status_int, buffer.data() + offset, sizeof(status_int));
    status_ = static_cast<ResultStatus>(status_int);
    offset += sizeof(status_int);
    
    // Deserialize execution_time
    std::memcpy(&execution_time_, buffer.data() + offset, sizeof(execution_time_));
    offset += sizeof(execution_time_);
    
    // Deserialize data vector
    size_t data_size;
    std::memcpy(&data_size, buffer.data() + offset, sizeof(data_size));
    offset += sizeof(data_size);
    
    data_.resize(data_size);
    for (size_t i = 0; i < data_size; i++) {
        std::memcpy(&data_[i], buffer.data() + offset, sizeof(double));
        offset += sizeof(double);
    }
    
    // Deserialize error message
    size_t msg_size;
    std::memcpy(&msg_size, buffer.data() + offset, sizeof(msg_size));
    offset += sizeof(msg_size);
    
    error_message_.assign(buffer.begin() + offset, buffer.begin() + offset + msg_size);
}

bool Result::isValid() const {
    return status_ == ResultStatus::SUCCESS && !data_.empty();
}

} // namespace distributed

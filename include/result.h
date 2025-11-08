#ifndef RESULT_H
#define RESULT_H

#include <vector>
#include <string>
#include <chrono>

namespace distributed {

enum class ResultStatus {
    SUCCESS,
    FAILURE,
    TIMEOUT,
    RETRY
};

class Result {
public:
    Result(int task_id, int worker_rank);
    
    // Getters
    int getTaskId() const { return task_id_; }
    int getWorkerRank() const { return worker_rank_; }
    ResultStatus getStatus() const { return status_; }
    const std::vector<double>& getData() const { return data_; }
    double getExecutionTime() const { return execution_time_; }
    const std::string& getErrorMessage() const { return error_message_; }
    
    // Setters
    void setStatus(ResultStatus status) { status_ = status; }
    void setData(const std::vector<double>& data) { data_ = data; }
    void setExecutionTime(double time) { execution_time_ = time; }
    void setErrorMessage(const std::string& msg) { error_message_ = msg; }
    
    // Serialization for MPI
    std::vector<char> serialize() const;
    void deserialize(const std::vector<char>& buffer);
    
    // Validation
    bool isValid() const;

private:
    int task_id_;
    int worker_rank_;
    ResultStatus status_;
    std::vector<double> data_;
    double execution_time_;
    std::string error_message_;
    std::chrono::system_clock::time_point timestamp_;
};

} // namespace distributed

#endif // RESULT_H

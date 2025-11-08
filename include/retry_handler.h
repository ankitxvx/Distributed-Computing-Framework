#ifndef RETRY_HANDLER_H
#define RETRY_HANDLER_H

#include <memory>
#include <chrono>
#include <functional>
#include "task.h"
#include "result.h"

namespace distributed {

enum class RetryStrategy {
    IMMEDIATE,
    EXPONENTIAL_BACKOFF,
    LINEAR_BACKOFF,
    CUSTOM
};

class RetryHandler {
public:
    RetryHandler(int max_retries, RetryStrategy strategy);
    ~RetryHandler() = default;
    
    // Retry execution
    bool shouldRetry(const Result& result) const;
    double calculateBackoffTime(int retry_count) const;
    
    // Task retry management
    bool retryTask(std::shared_ptr<Task> task, 
                   std::function<Result(const Task&)> execute_func);
    
    // Configuration
    void setMaxRetries(int max_retries) { max_retries_ = max_retries; }
    void setRetryStrategy(RetryStrategy strategy) { strategy_ = strategy; }
    void setBaseBackoffTime(double seconds) { base_backoff_time_ = seconds; }
    void setMaxBackoffTime(double seconds) { max_backoff_time_ = seconds; }
    
    // Custom retry condition
    void setRetryCondition(std::function<bool(const Result&)> condition);
    
    // Statistics
    int getTotalRetries() const { return total_retries_; }
    int getSuccessfulRetries() const { return successful_retries_; }
    double getAverageRetryTime() const;

private:
    int max_retries_;
    RetryStrategy strategy_;
    double base_backoff_time_;
    double max_backoff_time_;
    
    std::function<bool(const Result&)> retry_condition_;
    
    // Statistics
    int total_retries_;
    int successful_retries_;
    double total_retry_time_;
    
    // Backoff calculations
    double exponentialBackoff(int retry_count) const;
    double linearBackoff(int retry_count) const;
    void waitForBackoff(double backoff_time) const;
};

} // namespace distributed

#endif // RETRY_HANDLER_H

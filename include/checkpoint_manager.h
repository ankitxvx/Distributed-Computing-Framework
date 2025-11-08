#ifndef CHECKPOINT_MANAGER_H
#define CHECKPOINT_MANAGER_H

#include <string>
#include <map>
#include <vector>
#include <memory>
#include <fstream>
#include "task.h"

namespace distributed {

struct Checkpoint {
    int task_id;
    int worker_rank;
    std::string state_data;
    std::chrono::system_clock::time_point timestamp;
    std::vector<double> intermediate_results;
};

class CheckpointManager {
public:
    CheckpointManager(const std::string& checkpoint_dir);
    ~CheckpointManager() = default;
    
    // Checkpoint operations
    bool saveCheckpoint(const Checkpoint& checkpoint);
    bool loadCheckpoint(int task_id, Checkpoint& checkpoint);
    bool deleteCheckpoint(int task_id);
    
    // Periodic checkpointing
    void setCheckpointInterval(double seconds) { checkpoint_interval_ = seconds; }
    bool shouldCheckpoint(int task_id) const;
    
    // Recovery
    std::vector<Checkpoint> getAllCheckpoints() const;
    bool recoverFromCheckpoint(int task_id, std::shared_ptr<Task> task);
    
    // Cleanup
    void cleanupOldCheckpoints(int max_age_seconds);
    void clearAllCheckpoints();
    
    // Statistics
    int getCheckpointCount() const { return checkpoints_.size(); }
    size_t getTotalCheckpointSize() const;

private:
    std::string checkpoint_dir_;
    double checkpoint_interval_;
    std::map<int, Checkpoint> checkpoints_;
    std::map<int, std::chrono::system_clock::time_point> last_checkpoint_time_;
    
    // File I/O
    std::string getCheckpointFilename(int task_id) const;
    bool writeCheckpointToFile(const Checkpoint& checkpoint);
    bool readCheckpointFromFile(int task_id, Checkpoint& checkpoint);
    
    // Serialization
    std::vector<char> serializeCheckpoint(const Checkpoint& checkpoint) const;
    bool deserializeCheckpoint(const std::vector<char>& data, Checkpoint& checkpoint);
};

} // namespace distributed

#endif // CHECKPOINT_MANAGER_H

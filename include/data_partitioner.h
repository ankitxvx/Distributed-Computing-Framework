#ifndef DATA_PARTITIONER_H
#define DATA_PARTITIONER_H

#include <vector>
#include <memory>

namespace distributed {

enum class PartitionStrategy {
    BLOCK,
    CYCLIC,
    DYNAMIC,
    CUSTOM
};

template<typename T>
class DataPartitioner {
public:
    virtual ~DataPartitioner() = default;
    
    // Partition data into chunks
    virtual std::vector<std::vector<T>> partition(
        const std::vector<T>& data, 
        int num_partitions
    ) const = 0;
    
    // Merge partitioned results
    virtual std::vector<T> merge(
        const std::vector<std::vector<T>>& partitions
    ) const;
    
    // Calculate optimal partition size
    virtual std::vector<int> calculatePartitionSizes(
        int data_size, 
        int num_partitions,
        const std::vector<double>& node_capacities
    ) const;
    
    // Handle overlapping data for certain algorithms
    virtual std::vector<std::vector<T>> partitionWithOverlap(
        const std::vector<T>& data,
        int num_partitions,
        int overlap_size
    ) const;

protected:
    int calculateChunkSize(int total_size, int num_chunks) const {
        return (total_size + num_chunks - 1) / num_chunks;
    }
};

// Block partitioning: contiguous chunks
template<typename T>
class BlockPartitioner : public DataPartitioner<T> {
public:
    std::vector<std::vector<T>> partition(
        const std::vector<T>& data,
        int num_partitions
    ) const override;
};

// Cyclic partitioning: round-robin distribution
template<typename T>
class CyclicPartitioner : public DataPartitioner<T> {
public:
    std::vector<std::vector<T>> partition(
        const std::vector<T>& data,
        int num_partitions
    ) const override;
};

// Dynamic partitioning: based on computational load
template<typename T>
class DynamicPartitioner : public DataPartitioner<T> {
public:
    DynamicPartitioner(const std::vector<double>& node_weights);
    
    std::vector<std::vector<T>> partition(
        const std::vector<T>& data,
        int num_partitions
    ) const override;

private:
    std::vector<double> node_weights_;
};

} // namespace distributed

#endif // DATA_PARTITIONER_H

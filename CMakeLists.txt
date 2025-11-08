cmake_minimum_required(VERSION 3.10)
project(DistributedComputingFramework VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find MPI
find_package(MPI REQUIRED)

# Include directories
include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${MPI_CXX_INCLUDE_DIRS}
)

# Compiler flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O3")
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

# Source files
set(FRAMEWORK_SOURCES
    src/core/master_node.cpp
    src/core/worker_node.cpp
    src/core/task.cpp
    src/core/result.cpp
    src/partitioning/data_partitioner.cpp
    src/partitioning/block_partitioner.cpp
    src/partitioning/cyclic_partitioner.cpp
    src/load_balancing/load_balancer.cpp
    src/load_balancing/dynamic_balancer.cpp
    src/load_balancing/static_balancer.cpp
    src/fault_tolerance/fault_manager.cpp
    src/fault_tolerance/checkpoint_manager.cpp
    src/fault_tolerance/retry_handler.cpp
)

# Create static library
add_library(distributed_framework STATIC ${FRAMEWORK_SOURCES})
target_link_libraries(distributed_framework ${MPI_CXX_LIBRARIES})

# Main executable
add_executable(distributed_framework_main src/main.cpp)
target_link_libraries(distributed_framework_main distributed_framework ${MPI_CXX_LIBRARIES})

# Example executables
add_executable(matrix_multiply src/examples/matrix_multiply.cpp)
target_link_libraries(matrix_multiply distributed_framework ${MPI_CXX_LIBRARIES})

add_executable(monte_carlo_pi src/examples/monte_carlo_pi.cpp)
target_link_libraries(monte_carlo_pi distributed_framework ${MPI_CXX_LIBRARIES})

add_executable(distributed_sort src/examples/distributed_sort.cpp)
target_link_libraries(distributed_sort distributed_framework ${MPI_CXX_LIBRARIES})

# Tests
enable_testing()
add_subdirectory(tests)

# Installation
install(TARGETS distributed_framework_main DESTINATION bin)
install(DIRECTORY include/ DESTINATION include)

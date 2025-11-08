#!/bin/bash

# Build script for Distributed Computing Framework

echo "Building Distributed Computing Framework..."

# Create build directory
mkdir -p build
cd build

# Configure with CMake
echo "Configuring with CMake..."
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
echo "Compiling..."
make -j$(nproc)

# Check if build was successful
if [ $? -eq 0 ]; then
    echo ""
    echo "Build successful!"
    echo ""
    echo "Executables created:"
    echo "  - distributed_framework_main"
    echo "  - matrix_multiply"
    echo "  - monte_carlo_pi"
    echo "  - distributed_sort"
    echo ""
    echo "To run examples:"
    echo "  mpirun -np 4 ./distributed_framework_main"
    echo "  mpirun -np 4 ./matrix_multiply 1000"
    echo "  mpirun -np 8 ./monte_carlo_pi 1000000000"
else
    echo "Build failed!"
    exit 1
fi

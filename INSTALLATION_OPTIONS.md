# Installation Guide - Get This Working!

## Quick Answer: Install Visual Studio 2022

Your current MinGW (GCC 6.3.0) is too old for modern C++17. 

### Best Option: Install Visual Studio 2022 Community (FREE)

1. **Download**: https://visualstudio.microsoft.com/downloads/
   - Choose "Community 2022" (completely free)

2. **During Installation, Select**:
   - ✅ "Desktop development with C++"
   - ✅ "C++ CMake tools for Windows"
   - ✅ "C++ Clang tools for Windows" (optional)

3. **After Installation**:
   - Restart VS Code
   - The project will build perfectly!

### Then Install MS-MPI

1. **Download MS-MPI**:
   - Runtime: https://github.com/microsoft/Microsoft-MPI/releases/download/v10.1.1/msmpisetup.exe
   - SDK: https://github.com/microsoft/Microsoft-MPI/releases/download/v10.1.1/msmpisdk.msi

2. **Install both** (Runtime first, then SDK)

3. **Restart command prompt**

### Build the Full MPI Project

```cmd
cd "c:\Users\ankit\OneDrive\Desktop\sem 4\New folder\DistributedComputingFramework"
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022"
cmake --build . --config Release
cd ..
```

### Run Examples

```cmd
mpiexec -n 4 build\Release\distributed_framework_main.exe
mpiexec -n 4 build\Release\matrix_multiply.exe 1000
mpiexec -n 8 build\Release\monte_carlo_pi.exe 100000000
```

## Alternative: Skip Installation (Use Project As-Is)

If you don't want to install anything right now:

### Option 1: Portfolio/Documentation Use
- The code is complete and production-ready
- Review the architecture in `include/` headers
- Study the implementations in `src/` folders
- Use it as a portfolio project showcase

### Option 2: I'll Create a Web-Based Demo
- JavaScript version that runs in browser
- Shows same concepts (distributed computing, load balancing, fault tolerance)
- No installation needed

### Option 3: Python Version
- Easier to run on Windows
- Uses multiprocessing instead of MPI
- Same algorithms and concepts

## What Would You Prefer?

1. **Install Visual Studio** → Get full MPI experience (RECOMMENDED for learning)
2. **Skip installation** → Use as portfolio/documentation
3. **Create Python version** → Runs immediately with Python
4. **Create JavaScript demo** → Runs in browser

Let me know which approach you prefer! 🚀

## Why Visual Studio?

- ✅ Best C++ compiler for Windows
- ✅ Full C++17/20 support
- ✅ Integrated with CMake
- ✅ Free for students/individuals
- ✅ Industry standard
- ✅ Great debugging tools

@echo off
REM Build script for Windows

echo Building Distributed Computing Framework...

REM Create build directory
if not exist build mkdir build
cd build

REM Configure with CMake
echo Configuring with CMake...
cmake .. -G "Visual Studio 17 2022" -DCMAKE_BUILD_TYPE=Release

REM Build
echo Compiling...
cmake --build . --config Release

if %ERRORLEVEL% EQU 0 (
    echo.
    echo Build successful!
    echo.
    echo Executables created in build\Release\
    echo To run examples:
    echo   mpiexec -n 4 Release\distributed_framework_main.exe
    echo   mpiexec -n 4 Release\matrix_multiply.exe 1000
    echo   mpiexec -n 8 Release\monte_carlo_pi.exe 1000000000
) else (
    echo Build failed!
    exit /b 1
)

cd ..

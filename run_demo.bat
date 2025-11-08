@echo off
echo Compiling demo...
g++ -std=c++11 -O2 demo.cpp -o demo.exe
if %ERRORLEVEL% EQU 0 (
    echo.
    echo Build successful! Running demo...
    echo.
    demo.exe
) else (
    echo Build failed!
    pause
)

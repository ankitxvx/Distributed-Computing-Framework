@echo off
echo ===============================================
echo Microsoft MPI Installation Helper
echo ===============================================
echo.
echo This script will guide you through installing MS-MPI
echo.
echo IMPORTANT: You need to download MS-MPI manually first!
echo.
echo Step 1: Download MS-MPI Runtime and SDK
echo ----------------------------------------
echo Visit: https://github.com/microsoft/Microsoft-MPI/releases
echo.
echo Download these two files:
echo   1. msmpisetup.exe (Runtime)
echo   2. msmpisdk.msi (SDK)
echo.
echo Step 2: Install
echo ---------------
echo Run msmpisetup.exe FIRST, then msmpisdk.msi
echo.
echo Step 3: Verify Installation
echo ---------------------------
echo After installation, restart this command prompt and run:
echo   mpiexec -help
echo.
echo ===============================================
echo Press any key to open the MS-MPI releases page...
pause >nul
start https://github.com/microsoft/Microsoft-MPI/releases
echo.
echo After installing MS-MPI, run build.bat to compile the project.
echo.
pause

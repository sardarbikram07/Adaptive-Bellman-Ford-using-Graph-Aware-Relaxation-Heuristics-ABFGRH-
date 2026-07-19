@echo off
setlocal enabledelayedexpansion

echo ===================================================
echo Configuring MSVC C++ Compiler Environment
echo ===================================================

:: Check for MSVC vcvars64.bat
set "VCVARS_PATH=D:\VS\VC\Auxiliary\Build\vcvars64.bat"
if exist "!VCVARS_PATH!" (
    echo Found vcvars64.bat at: !VCVARS_PATH!
    call "!VCVARS_PATH!"
) else (
    echo WARNING: vcvars64.bat not found at !VCVARS_PATH!.
    echo Attempting build with default environment path variables.
)

:: Locate CMake
set "CMAKE_EXE=cmake"
set "WINGET_CMAKE=C:\Users\Bikram Sardar\AppData\Local\Microsoft\WinGet\Packages\Kitware.CMake_Microsoft.Winget.Source_8wekyb3d8bbwe\cmake-4.4.0-windows-x86_64\bin\cmake.exe"

if exist "!WINGET_CMAKE!" (
    set "CMAKE_EXE=!WINGET_CMAKE!"
    echo Using winget CMake at: !CMAKE_EXE!
) else (
    echo Using system PATH CMake: !CMAKE_EXE!
)

:: Build directory configuration
if not exist "build" (
    mkdir "build"
)

echo.
echo ===================================================
echo Configuring CMake Project
echo ===================================================
"!CMAKE_EXE!" -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="D:/Qt/6.6.2/msvc2019_64"

if %ERRORLEVEL% neq 0 (
    echo ERROR: CMake configuration failed.
    exit /b %ERRORLEVEL%
)

echo.
echo ===================================================
echo Building Project Targets
echo ===================================================
"!CMAKE_EXE!" --build build --config Release --target ALL_BUILD

if %ERRORLEVEL% neq 0 (
    echo ERROR: Compilation build failed.
    exit /b %ERRORLEVEL%
)

echo.
echo ===================================================
echo Build Successful!
echo ===================================================
exit /b 0

@echo off
setlocal
cd /d "%~dp0.."
where cmake.exe >nul 2>nul || (echo Install CMake and Visual Studio C++ Build Tools to build from source. & exit /b 1)
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 || exit /b 1
cmake --build build --config Release --parallel || exit /b 1
ctest --test-dir build -C Release --output-on-failure || exit /b 1
echo Built: build\Release\ClipHarbor.exe

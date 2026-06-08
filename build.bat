@echo off
cls
cmake -G "MinGW Makefiles" -S . -B build
cmake --build build
build\project.exe
pause
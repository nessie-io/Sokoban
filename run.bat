@echo off
setlocal
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
if not exist "build-win\build.ninja" (
    cmake -S . -B build-win -G Ninja || exit /b 1
)
cmake --build build-win || exit /b 1
build-win\Gravity_Sokoban.exe %*

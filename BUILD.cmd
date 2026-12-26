@echo off
setlocal
cd /d "%~dp0"
rem MinGW-w64 POSIX, x86-64. The raw binary and the finished one use different paths.
if not exist "Source\Dialogue.bin" exit /b 2
g++ -std=c++17 -Wa,-mbig-obj -O2 --param=ggc-min-expand=32 -mwindows gridlock.cpp -o gridlock-code.exe -static -Wl,--stack,16777216 -lopengl32 -lgdi32 -lgdiplus -lole32 -lavrt -lwinmm -ld3d11 -ldxgi -lxinput9_1_0
if errorlevel 1 exit /b 1
copy /b /y "gridlock-code.exe"+"Source\Dialogue.bin" "gridlock-rebuilt.exe" >nul
if errorlevel 1 exit /b 1
set "GRIDLOCK_VOICE_TEST=1"
start "" /b /wait "gridlock-rebuilt.exe"
exit /b %errorlevel%

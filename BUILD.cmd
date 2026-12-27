@echo off
setlocal
cd /d "%~dp0"
ninja -j 3 %*
exit /b %errorlevel%

@echo off
cd /d "%~dp0"
where gcc >nul 2>nul || (echo GCC not found. Install MinGW-w64 and add its bin folder to PATH. & pause & exit /b)

gcc -O2 compiler\engine.c -o engine.exe || (pause & exit /b)
gcc -O2 backend\server.c -o server.exe -lws2_32 || (pause & exit /b)
start "" cmd /c "timeout /t 2 >nul & start http://localhost:3000"
server.exe
pause

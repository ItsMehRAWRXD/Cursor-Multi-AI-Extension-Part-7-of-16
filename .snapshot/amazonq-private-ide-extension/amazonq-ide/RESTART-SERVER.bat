@echo off
echo Restarting Amazon Q IDE Server
echo ================================

echo [1/3] Killing existing processes...
for /f "tokens=5" %%a in ('netstat -ano ^| findstr :3000 ^| findstr LISTENING') do taskkill /F /PID %%a 2>nul

echo [2/3] Waiting for port release...
ping 127.0.0.1 -n 3 >nul

echo [3/3] Starting server...
start "Amazon Q IDE Server" cmd /k "node server\basic-server.js"

echo.
echo Server restarted successfully
echo Open http://localhost:3000
ping 127.0.0.1 -n 3 >nul
exit /b 0

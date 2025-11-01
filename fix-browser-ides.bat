@echo off
echo ===============================================
echo 🔧 Browser IDE Fixer - Chrome DevTools MCP
echo ===============================================

REM Install dependencies
echo [SETUP] Installing debugging tools...
npm install puppeteer express

REM Start Chrome with debugging
echo [CHROME] Starting Chrome with DevTools...
start chrome --remote-debugging-port=9222 --disable-web-security --user-data-dir=temp-chrome

REM Wait for Chrome to start
timeout /t 3 /nobreak >nul

REM Start debugger server
echo [SERVER] Starting IDE debugger...
node browser-ide-debugger.js &

REM Wait for server
timeout /t 2 /nobreak >nul

echo.
echo [READY] Browser IDE Debugger active!
echo.
echo Available IDEs to debug:
echo   • Diggz Streamer: http://localhost:3001
echo   • Real-Debrid Player: http://localhost:3000  
echo   • Amazon Q IDE: http://localhost:8080
echo.
echo Debug Commands:
echo   curl -X POST http://localhost:3002/debug/init
echo   curl -X POST http://localhost:3002/debug/ide -d "{\"url\":\"http://localhost:3001\"}"
echo   curl -X POST http://localhost:3002/debug/fix
echo.
echo Chrome DevTools: http://localhost:9222
pause
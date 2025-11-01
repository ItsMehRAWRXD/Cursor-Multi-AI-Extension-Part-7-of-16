@echo off
echo Setting up Jackett bypass...

echo 1. Download Jackett from GitHub
start https://github.com/Jackett/Jackett/releases/latest

echo 2. Install and configure indexers
echo    - 1337x
echo    - RARBG  
echo    - ThePirateBay
echo    - KickassTorrents

echo 3. Get API key from Jackett dashboard
echo    - Open http://localhost:9117
echo    - Copy API key
echo    - Update server.js JACKETT_KEY

echo 4. Install dependencies
npm install

echo 5. Start server
npm start

pause
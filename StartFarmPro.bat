@echo off
title FarmPro - Smart Farm Dashboard Server
color 0A

echo.
echo  ============================================
echo     _____                  ____
echo    / ____|                |  _ \
echo   ^| ^|  __  __ _ _ __ _ __ ^| ^|_) ^| _ __ ___
echo   ^| ^| ^|_ ^|/ _` ^| '__^| '_ \^|  _ ^< ^| '__/ _ \
echo   ^| ^|__^| ^| (_^| ^| ^|  ^| ^| ^| ^| ^|_) ^|^| ^| ^| (_) ^|
echo    \_____^|\__,_^|_^|  ^|_^| ^|_^|____/ ^|_^|  \___/
echo.
echo  ============================================
echo   Smart Farm Management System - v1.0
echo  ============================================
echo.

:: Get Wi-Fi IP address
for /f "tokens=2 delims=:" %%a in ('ipconfig ^| findstr /c:"IPv4 Address" ^| findstr /v "169.254"') do (
    set IP=%%a
    goto :found
)
:found
set IP=%IP: =%

echo  [*] Detecting your local IP address...
echo  [+] Your Wi-Fi IP: %IP%
echo.
echo  ============================================
echo   ACCESS YOUR DASHBOARD AT:
echo.
echo   Local:   http://localhost:8080
echo   Network: http://%IP%:8080
echo.
echo   Share the Network URL with any device
echo   connected to the same Wi-Fi as the ESP32!
echo  ============================================
echo.
echo  [*] Starting server... (Don't close this window!)
echo.

:: Open browser automatically after 2 seconds
start "" timeout /t 2 /nobreak >nul
start "" "http://localhost:8080"

:: Start the Python HTTP server
python -m http.server 8080 --bind 0.0.0.0

echo.
echo  [!] Server stopped. Press any key to exit.
pause >nul

@echo off
REM Run blueprints example with console output visible
REM This keeps the console window attached so you can see log output

cd build\bin

echo ========================================
echo ImGui Node Editor - Console Mode
echo ========================================
echo.
echo Guided Links Logging Enabled
echo Press Ctrl+C to stop
echo ========================================
echo.

REM Run without Start-Process to keep console attached
blueprints-example_d.exe

echo.
echo ========================================
echo Application Exited
echo ========================================
pause


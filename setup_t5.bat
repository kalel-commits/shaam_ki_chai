@echo off
REM T5 NLP2SQL Integration Setup Script
echo ========================================
echo T5 NLP2SQL Integration Setup
echo ========================================
echo.

REM Check Python
echo [1/4] Checking Python installation...
python --version
if errorlevel 1 (
    echo ERROR: Python not found. Please install Python 3.8+
    pause
    exit /b 1
)

REM Check if Flask is installed
echo [2/4] Checking Flask installation...
python -c "import flask" 2>nul
if errorlevel 1 (
    echo Flask not found. Installing Flask...
    pip install flask transformers torch
)

REM Check model path
echo [3/4] Checking T5 model...
if not exist "t5_sql_model_final_v3" (
    echo WARNING: Model path not found: t5_sql_model_final_v3
    echo Please ensure the T5 model is in the project directory.
    echo You can also specify a custom path when running the server.
    echo.
    set /p model_path="Enter path to your T5 model (or press Enter to use default): "
    if "%model_path%"=="" set model_path=t5_sql_model_final_v3
) else (
    set model_path=t5_sql_model_final_v3
)

REM Start the server
echo [4/4] Starting T5 server...
echo.
echo ========================================
echo T5 Server Starting...
echo ========================================
echo Run this in a separate PowerShell window:
echo   cd %CD%
echo   python t5_server.py %model_path%
echo.
echo Then in another window:
echo   $env:T5_SERVER_URL = 'http://127.0.0.1:5000'
echo   $env:DB_PASS = 'your_password'
echo   .\build\Release\nl2sql_agent.exe
echo ========================================
echo.

REM Optional: Start server automatically
set /p start="Start T5 server now? (Y/N): "
if /i "%start%"=="Y" (
    echo Starting T5 server...
    start "T5 Server" python t5_server.py %model_path%
    echo.
    echo T5 server started in new window.
    echo Wait for "Server running on http://127.0.0.1:5000" message.
    echo Then run your C++ application.
)

pause

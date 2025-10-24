@echo off
REM NL2SQL AI Agent Build Script
echo ========================================
echo NL2SQL AI Agent Build Script
echo ========================================
echo.

REM Check if vcpkg is available
if not defined VCPKG_ROOT (
    echo ERROR: VCPKG_ROOT environment variable not set.
    echo Please set it to your vcpkg installation path, e.g.:
    echo   set VCPKG_ROOT=C:\vcpkg
    echo.
    echo If you don't have vcpkg, install it from: https://github.com/Microsoft/vcpkg
    pause
    exit /b 1
)

echo [1/4] Checking vcpkg installation...
if not exist "%VCPKG_ROOT%\vcpkg.exe" (
    echo ERROR: vcpkg.exe not found at %VCPKG_ROOT%
    echo Please check your VCPKG_ROOT path.
    pause
    exit /b 1
)

echo [2/4] Installing dependencies via vcpkg...
echo This may take a few minutes...
"%VCPKG_ROOT%\vcpkg.exe" install curl:x64-windows
"%VCPKG_ROOT%\vcpkg.exe" install nlohmann-json:x64-windows
"%VCPKG_ROOT%\vcpkg.exe" install openssl:x64-windows
"%VCPKG_ROOT%\vcpkg.exe" install mysql-connector-cpp:x64-windows

if errorlevel 1 (
    echo ERROR: Failed to install dependencies via vcpkg
    pause
    exit /b 1
)

echo [3/4] Configuring CMake...
if not exist "build" mkdir build
cd build

cmake .. -DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" -DCMAKE_BUILD_TYPE=Release

if errorlevel 1 (
    echo ERROR: CMake configuration failed
    echo Check that all dependencies are installed correctly
    pause
    exit /b 1
)

echo [4/4] Building application...
cmake --build . --config Release

if errorlevel 1 (
    echo ERROR: Build failed
    echo Check the error messages above
    pause
    exit /b 1
)

echo.
echo ========================================
echo Build completed successfully!
echo ========================================
echo.
echo Next steps:
echo 1. Set your database password:
echo    set DB_PASS=your_mysql_password
echo.
echo 2. Run the application:
echo    .\Release\nl2sql_agent.exe
echo.
echo 3. Optional - Start T5 server for local model:
echo    python t5_server.py path\to\your\model
echo    set T5_SERVER_URL=http://127.0.0.1:5000
echo.
pause

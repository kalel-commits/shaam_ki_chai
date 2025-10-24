# Quick Start Guide

## Prerequisites Checklist

- [ ] Windows 10/11
- [ ] Visual Studio 2019/2022 with C++ tools
- [ ] CMake 3.20+
- [ ] Python 3.8+
- [ ] MySQL Server with X Plugin (port 33060)

## Step-by-Step Setup

### 1. Install vcpkg (if not already installed)

```powershell
# Clone vcpkg
git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg
cd C:\vcpkg
.\bootstrap-vcpkg.bat

# Set environment variable
$env:VCPKG_ROOT = "C:\vcpkg"
```

### 2. Build the Application

**Option A: Use the build script (Recommended)**
```powershell
# Run the automated build script
.\build.bat
```

**Option B: Manual build**
```powershell
# Install dependencies
C:\vcpkg\vcpkg.exe install curl:x64-windows nlohmann-json:x64-windows openssl:x64-windows mysql-connector-cpp:x64-windows

# Build application
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

### 3. Set Environment Variables

```powershell
# Required: Database password
$env:DB_PASS = "your_mysql_password"

# Optional: For local T5 model
$env:T5_SERVER_URL = "http://127.0.0.1:5000"
```

### 4. Run the Application

```powershell
# Basic usage
.\build\Release\nl2sql_agent.exe

# With T5 server (if using local model)
python t5_server.py t5_sql_model_final_v3
# In another terminal:
$env:T5_SERVER_URL = "http://127.0.0.1:5000"
.\build\Release\nl2sql_agent.exe
```

## Common Issues & Solutions

### Build Fails
- **Issue**: "vcpkg not found"
- **Solution**: Set `$env:VCPKG_ROOT = "C:\vcpkg"`

### Runtime Errors
- **Issue**: "DB_PASS not set"
- **Solution**: Set `$env:DB_PASS = "your_password"`

- **Issue**: "Connection failed"
- **Solution**: Check MySQL server is running on port 33060

### T5 Server Issues
- **Issue**: "T5 server not responding"
- **Solution**: 
  1. Install Python dependencies: `pip install -r requirements.txt`
  2. Start server: `python t5_server.py model_path`
  3. Set URL: `$env:T5_SERVER_URL = "http://127.0.0.1:5000"`

## Testing Your Setup

1. **Test database connection**:
   ```powershell
   $env:DB_PASS = "your_password"
   .\build\Release\nl2sql_agent.exe
   ```

2. **Test T5 server**:
   ```powershell
   python t5_server.py t5_sql_model_final_v3
   # In another terminal:
   curl -X POST http://127.0.0.1:5000/health
   ```

## Example Usage

Once running, try these example questions:
- "How many employees are there?"
- "Show me all products with price greater than 100"
- "What is the average salary by department?"

Type `quit` to exit the application.

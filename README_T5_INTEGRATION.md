# T5 NLP2SQL Model Integration - Complete Setup Guide

## 🎯 Overview
Your T5 model (accuracy: 18.76% EM / 30.66% EX) is successfully integrated using a Python inference server approach. This is the most reliable method for T5 models.

## 📋 Quick Start (3 Steps)

### Step 1: Start the T5 Server
```powershell
# Navigate to your project directory
cd C:\Users\ajay\Desktop\xcv\NL2SQL-AI-Agent-

# Install Flask if needed
pip install flask transformers torch

# Start the T5 inference server
python t5_server.py C:\Users\ajay\t5_final\t5_sql_final_model
```

You should see:
```
✅ Model loaded successfully!
🚀 Starting T5 Inference Server...
📡 Server running on http://127.0.0.1:5000
```

### Step 2: Build the C++ Application
```powershell
# Set environment variables
$env:GEMINI_API_KEY = 'your_gemini_key'  # For fallback
$env:DB_PASS = 'your_mysql_password'

# Build the project
cd NL2SQL-AI-Agent-
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

### Step 3: Run the Application
```powershell
# Set T5 server URL
$env:T5_SERVER_URL = 'http://127.0.0.1:5000'

# Run the agent
.\build\Release\nl2sql_agent.exe
```

## 🔧 How It Works

```
┌─────────────────┐
│  C++ Agent      │
│  (main process) │
└────────┬────────┘
         │ HTTP POST
         │ "How many customers?"
         ▼
┌─────────────────┐
│  T5 Server      │  ← Your trained model
│  (Python)       │     18.76% EM / 30.66% EX
└────────┬────────┘
         │ SQL Query
         ▼
┌─────────────────┐
│  MySQL Database │
└─────────────────┘
```

## 📁 What Was Created

### New Files:
1. **`t5_server.py`** - Python Flask server that runs your T5 model
2. **`include/T5ServerClient.h`** - C++ client for T5 server
3. **`src/T5ServerClient.cpp`** - HTTP client implementation
4. **`T5_INTEGRATION_GUIDE.md`** - Detailed integration guide

### Modified Files:
1. **`include/NL2SQLAgent.h`** - Added T5 server support
2. **`src/NL2SQLAgent.cpp`** - Multi-mode operation (T5/Local/API)
3. **`src/main.cpp`** - Added T5_SERVER_URL configuration
4. **`CMakeLists.txt`** - Added T5ServerClient.cpp

## 🎮 Usage Examples

### Basic Query
```powershell
Q > How many customers are there?
```

### Complex Query
```powershell
Q > Show me all orders from customers in France
```

### Fallback Behavior
If T5 server is down, it automatically falls back to Gemini API.

## 🔍 Troubleshooting

### Problem: T5 Server Not Starting
```powershell
# Check if Flask is installed
pip install flask transformers torch

# Check if model path is correct
ls C:\Users\ajay\t5_final\t5_sql_final_model
```

### Problem: Connection Refused
```powershell
# Verify server is running
curl http://127.0.0.1:5000/health

# Should return: {"status":"healthy","model_loaded":true}
```

### Problem: Model Not Loading
```powershell
# Check if all required files exist
ls C:\Users\ajay\t5_final\t5_sql_final_model\*

# Should have: config.json, pytorch_model.bin, tokenizer files
```

### Problem: CUDA Errors
```powershell
# The server will automatically use CPU if GPU is not available
# No action needed - it will print "💻 Using CPU"
```

## 🚀 Performance Tips

1. **GPU Acceleration**: If you have CUDA, the server will use it automatically
2. **Batch Processing**: Use `/batch` endpoint for multiple queries
3. **Caching**: Consider adding Redis for query caching
4. **Load Balancing**: Run multiple server instances for high throughput

## 📊 Monitoring

### Check Server Health
```powershell
curl http://127.0.0.1:5000/health
```

### Test Single Query
```powershell
curl -X POST http://127.0.0.1:5000/predict `
  -H "Content-Type: application/json" `
  -d '{\"prompt\":\"How many customers?\"}'
```

### Test Batch Queries
```powershell
curl -X POST http://127.0.0.1:5000/batch `
  -H "Content-Type: application/json" `
  -d '{\"prompts\":[\"How many customers?\",\"Show all orders\"]}'
```

## 🎯 Next Steps

1. **Improve Accuracy**: Fine-tune your model with more data
2. **Add Validation**: Implement SQL syntax checking
3. **Logging**: Add query logging for analysis
4. **Optimization**: Use model quantization for faster inference
5. **Security**: Add authentication to T5 server

## 💡 Alternative Approaches

If you want to try other methods:

1. **Convert to ONNX**: Run `convert_t5_to_onnx.py` (may have issues)
2. **Use LibTorch**: Load PyTorch model directly in C++ (complex)
3. **Keep Server Approach**: **RECOMMENDED** - Most reliable for T5

## 📞 Support

If you encounter issues:
1. Check server logs in terminal
2. Verify environment variables are set
3. Test server independently before running C++ app
4. Use health check endpoint to verify connectivity

---

**You're all set!** Your T5 model is now integrated and ready to use! 🎉

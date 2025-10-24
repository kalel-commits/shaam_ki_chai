# T5 Model Integration Guide for C++

## Option 1: Use PyTorch C++ (LibTorch) - RECOMMENDED

T5 models are complex transformer models with autoregressive generation. Using LibTorch (PyTorch C++) is more reliable than ONNX for T5.

### Steps:

1. **Install LibTorch**
```powershell
# Download LibTorch from: https://pytorch.org/get-started/locally/
# Extract to C:\libtorch
```

2. **Update CMakeLists.txt** to use LibTorch instead of ONNX:
```cmake
# Find LibTorch
set(CMAKE_PREFIX_PATH "C:/libtorch")
find_package(Torch REQUIRED)
```

3. **Modify LocalModelClient** to use LibTorch JIT instead of ONNX

## Option 2: Create a Python Inference Server (EASIEST)

Since T5 models work best in Python, create a simple HTTP server that your C++ app can call.

### Run this Python server:
```python
# t5_server.py
from flask import Flask, request, jsonify
from transformers import T5ForConditionalGeneration, T5Tokenizer
import torch

app = Flask(__name__)

# Load your model
model_path = "./t5_sql_final_model"
model = T5ForConditionalGeneration.from_pretrained(model_path)
tokenizer = T5Tokenizer.from_pretrained(model_path)
model.eval()

@app.route('/predict', methods=['POST'])
def predict():
    data = request.json
    prompt = data.get('prompt', '')
    
    # Tokenize
    inputs = tokenizer(prompt, return_tensors="pt", padding=True, truncation=True, max_length=128)
    
    # Generate
    with torch.no_grad():
        outputs = model.generate(
            inputs['input_ids'],
            attention_mask=inputs['attention_mask'],
            max_length=128,
            num_beams=4,
            early_stopping=True
        )
    
    sql = tokenizer.decode(outputs[0], skip_special_tokens=True)
    
    return jsonify({'sql': sql})

if __name__ == '__main__':
    app.run(host='127.0.0.1', port=5000)
```

### Update your C++ code to call this server:
```cpp
// In LocalModelClient.cpp, replace ONNX with HTTP call
std::string callLocalServer(const std::string& prompt) {
    // Make HTTP POST request to localhost:5000/predict
    // Return the SQL from response
}
```

## Option 3: Convert to ONNX (Complex)

The convert_t5_to_onnx.py script will attempt conversion, but T5's autoregressive nature makes this challenging.

## Recommendation

**Use Option 2 (Python Server)** - It's the most reliable and easiest to implement. Your C++ app will make HTTP requests to localhost, which is very fast for local inference.

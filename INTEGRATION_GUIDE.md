# NLP2SQL Model Integration Guide

## Overview
This guide shows how to integrate your trained NLP2SQL model into the existing C++ agent. The system now supports both local model inference and API-based inference.

## Prerequisites

### 1. Install ONNX Runtime
```powershell
# Install ONNX Runtime via vcpkg
vcpkg install onnxruntime:x64-windows
```

### 2. Convert Your Model to ONNX Format
If your model is not already in ONNX format, you'll need to convert it:

**For PyTorch models:**
```python
import torch
import torch.onnx

# Load your trained model
model = YourNLP2SQLModel()
model.load_state_dict(torch.load('your_model.pth'))
model.eval()

# Create dummy input (adjust dimensions based on your model)
dummy_input = torch.randn(1, 512)  # Example: batch_size=1, sequence_length=512

# Export to ONNX
torch.onnx.export(
    model,
    dummy_input,
    "nl2sql_model.onnx",
    export_params=True,
    opset_version=11,
    do_constant_folding=True,
    input_names=['input'],
    output_names=['output'],
    dynamic_axes={
        'input': {0: 'batch_size'},
        'output': {0: 'batch_size'}
    }
)
```

**For TensorFlow models:**
```python
import tensorflow as tf

# Load your model
model = tf.keras.models.load_model('your_model.h5')

# Convert to ONNX using tf2onnx
# First install: pip install tf2onnx
import tf2onnx

# Convert
spec = (tf.TensorSpec((None, 512), tf.float32, name="input"),)
output_path = "nl2sql_model.onnx"
model_proto, _ = tf2onnx.convert.from_keras(model, input_signature=spec, opset=11)
with open(output_path, "wb") as f:
    f.write(model_proto.SerializeToString())
```

## Building the Project

### 1. Set Environment Variables
```powershell
# Required for API fallback
$env:GEMINI_API_KEY = 'your_gemini_api_key'

# Required for database connection
$env:DB_PASS = 'your_mysql_password'

# Optional: Path to your ONNX model
$env:MODEL_PATH = 'C:\path\to\your\nl2sql_model.onnx'
```

### 2. Build the Project
```powershell
# Clean previous build
Remove-Item -Recurse -Force build -ErrorAction SilentlyContinue

# Configure with vcpkg toolchain
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=C:\Users\Prajwal\vcpkg\scripts\buildsystems\vcpkg.cmake

# Build
cmake --build build --config Release
```

## Usage

### Using Local Model
```powershell
# Set model path
$env:MODEL_PATH = 'C:\path\to\your\nl2sql_model.onnx'

# Run the agent
.\build\Release\nl2sql_agent.exe
```

### Using API Fallback
```powershell
# Don't set MODEL_PATH or set it to empty
$env:MODEL_PATH = ''

# Run the agent (will use Gemini API)
.\build\Release\nl2sql_agent.exe
```

## Customizing the Model Integration

### 1. Adjust Tokenizer
The current implementation uses a simple tokenizer. You may need to modify `LocalModelClient.cpp` to match your model's tokenization:

```cpp
// In LocalModelClient.cpp, modify the SimpleTokenizer class
class SimpleTokenizer {
    // Replace initializeBasicVocab() with your actual vocabulary
    void initializeBasicVocab() {
        // Load your actual tokenizer vocabulary here
        // This could be from a file or hardcoded based on your training
    }
};
```

### 2. Adjust Input/Output Processing
Modify the `preprocessText()` and `postprocessOutput()` methods to match your model's expected input/output format:

```cpp
std::vector<float> LocalModelClient::preprocessText(const std::string& text) {
    // Implement your specific preprocessing:
    // - Tokenization
    // - Padding/truncation
    // - Feature extraction
    // - Normalization
}

std::string LocalModelClient::postprocessOutput(const std::vector<float>& output) {
    // Implement your specific postprocessing:
    // - Convert model output to SQL tokens
    // - Apply grammar rules
    // - Validate SQL syntax
}
```

### 3. Model Input/Output Dimensions
Update the model dimensions in `LocalModelClient.cpp`:

```cpp
// Adjust these based on your model
const int MAX_SEQUENCE_LENGTH = 512;  // Your model's max input length
const int VOCAB_SIZE = 10000;         // Your vocabulary size
const int OUTPUT_SIZE = 1000;         // Your model's output size
```

## Testing Your Integration

### 1. Test Model Loading
```cpp
// Add this to test model loading
LocalModelClient client("path/to/your/model.onnx");
if (client.loadModel()) {
    std::cout << "Model loaded successfully!" << std::endl;
} else {
    std::cout << "Failed to load model!" << std::endl;
}
```

### 2. Test Inference
```cpp
// Test with a simple query
std::string testPrompt = "Show me all customers";
std::string sql = client.getSQLQuery(testPrompt);
std::cout << "Generated SQL: " << sql << std::endl;
```

## Troubleshooting

### Common Issues:

1. **ONNX Runtime not found:**
   - Ensure vcpkg installed onnxruntime correctly
   - Check CMakeLists.txt includes the correct vcpkg path

2. **Model loading fails:**
   - Verify model file exists and is readable
   - Check model is in correct ONNX format
   - Ensure model input/output dimensions match your code

3. **Inference errors:**
   - Check input preprocessing matches training
   - Verify output postprocessing logic
   - Test with simple inputs first

4. **Performance issues:**
   - Consider using GPU provider for ONNX Runtime
   - Optimize model with quantization
   - Adjust batch sizes

### Debug Mode:
Add debug output to see what's happening:

```cpp
// In LocalModelClient::getSQLQuery()
std::cout << "[DEBUG] Input prompt: " << prompt << std::endl;
std::cout << "[DEBUG] Input shape: ";
for (auto dim : inputShape) std::cout << dim << " ";
std::cout << std::endl;
std::cout << "[DEBUG] Output shape: ";
for (auto dim : outputShapes[0]) std::cout << dim << " ";
std::cout << std::endl;
```

## Next Steps

1. **Optimize Performance:** Consider model quantization and GPU acceleration
2. **Add Validation:** Implement SQL syntax validation before execution
3. **Error Handling:** Add better error recovery and fallback mechanisms
4. **Batch Processing:** Support multiple queries at once
5. **Model Updates:** Implement hot-swapping of model files

## Support

If you encounter issues:
1. Check the debug output
2. Verify your model format and dimensions
3. Test with a simple model first
4. Ensure all dependencies are correctly installed

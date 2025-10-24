#include "../include/LocalModelClient.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <map>
#include <unordered_map>

// ONNX Runtime includes
#include <onnxruntime_cxx_api.h>

// Simple tokenizer implementation (you may need to adjust based on your model)
class SimpleTokenizer {
private:
    std::unordered_map<std::string, int> vocab;
    std::unordered_map<int, std::string> reverseVocab;
    int maxLength;
    
public:
    SimpleTokenizer(int maxLen = 512) : maxLength(maxLen) {
        // Initialize with basic vocabulary
        // You should load your actual tokenizer vocabulary here
        initializeBasicVocab();
    }
    
    void initializeBasicVocab() {
        // Basic vocabulary - replace with your actual tokenizer
        std::vector<std::string> basicTokens = {
            "<PAD>", "<UNK>", "<START>", "<END>", "SELECT", "FROM", "WHERE", "AND", "OR", "ORDER", "BY", "GROUP", "HAVING",
            "INSERT", "UPDATE", "DELETE", "CREATE", "DROP", "ALTER", "TABLE", "DATABASE", "INDEX", "VIEW",
            "COUNT", "SUM", "AVG", "MIN", "MAX", "DISTINCT", "AS", "JOIN", "LEFT", "RIGHT", "INNER", "OUTER",
            "ON", "IN", "NOT", "NULL", "LIKE", "BETWEEN", "EXISTS", "CASE", "WHEN", "THEN", "ELSE", "END"
        };
        
        for (size_t i = 0; i < basicTokens.size(); ++i) {
            vocab[basicTokens[i]] = static_cast<int>(i);
            reverseVocab[static_cast<int>(i)] = basicTokens[i];
        }
    }
    
    std::vector<int> encode(const std::string& text) {
        std::vector<int> tokens;
        tokens.push_back(vocab["<START>"]);
        
        // Simple word-based tokenization
        std::istringstream iss(text);
        std::string word;
        while (iss >> word && tokens.size() < maxLength - 1) {
            // Convert to uppercase for consistency
            std::transform(word.begin(), word.end(), word.begin(), ::toupper);
            
            if (vocab.find(word) != vocab.end()) {
                tokens.push_back(vocab[word]);
            } else {
                tokens.push_back(vocab["<UNK>"]);
            }
        }
        
        tokens.push_back(vocab["<END>"]);
        
        // Pad to max length
        while (tokens.size() < maxLength) {
            tokens.push_back(vocab["<PAD>"]);
        }
        
        return tokens;
    }
    
    std::string decode(const std::vector<int>& tokens) {
        std::string result;
        for (int token : tokens) {
            if (token == vocab["<END>"]) break;
            if (token == vocab["<START>"]) continue;
            if (token == vocab["<PAD>"]) continue;
            
            if (reverseVocab.find(token) != reverseVocab.end()) {
                if (!result.empty()) result += " ";
                result += reverseVocab[token];
            }
        }
        return result;
    }
};

LocalModelClient::LocalModelClient(const std::string& modelPath) 
    : modelPath(modelPath), modelLoaded(false) {
    initializeONNX();
}

LocalModelClient::~LocalModelClient() {
    // ONNX Runtime cleanup is handled automatically by unique_ptr
}

void LocalModelClient::initializeONNX() {
    try {
        ortEnv = std::make_unique<Ort::Env>(ORT_LOGGING_LEVEL_WARNING, "NL2SQL_Model");
        sessionOptions = std::make_unique<Ort::SessionOptions>();
        allocator = std::make_unique<Ort::AllocatorWithDefaultOptions>();
        memoryInfo = std::make_unique<Ort::MemoryInfo>(Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator, OrtMemTypeCPU));
        
        // Configure session options
        sessionOptions->SetIntraOpNumThreads(1);
        sessionOptions->SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_EXTENDED);
        
        std::cout << "[LocalModel] ONNX Runtime initialized successfully." << std::endl;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to initialize ONNX Runtime: " + std::string(e.what()));
    }
}

bool LocalModelClient::loadModel() {
    try {
        if (modelPath.empty()) {
            std::cerr << "[LocalModel] Error: Model path is empty." << std::endl;
            return false;
        }
        
        // Check if model file exists
        std::ifstream file(modelPath);
        if (!file.good()) {
            std::cerr << "[LocalModel] Error: Model file not found: " << modelPath << std::endl;
            return false;
        }
        file.close();
        
        // Load the ONNX model
        ortSession = std::make_unique<Ort::Session>(*ortEnv, modelPath.c_str(), *sessionOptions);
        
        // Get model input/output information
        getModelInfo();
        
        modelLoaded = true;
        std::cout << "[LocalModel] Model loaded successfully from: " << modelPath << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "[LocalModel] Error loading model: " << e.what() << std::endl;
        modelLoaded = false;
        return false;
    }
}

void LocalModelClient::getModelInfo() {
    if (!ortSession) return;
    
    // Get input names and shapes
    size_t numInputNodes = ortSession->GetInputCount();
    inputNames.clear();
    inputShapes.clear();
    
    for (size_t i = 0; i < numInputNodes; i++) {
        auto inputName = ortSession->GetInputNameAllocated(i, *allocator);
        inputNames.push_back(inputName.get());
        
        auto inputTypeInfo = ortSession->GetInputTypeInfo(i);
        auto inputTensorInfo = inputTypeInfo.GetTensorTypeAndShapeInfo();
        auto inputShape = inputTensorInfo.GetShape();
        inputShapes.push_back(inputShape);
    }
    
    // Get output names and shapes
    size_t numOutputNodes = ortSession->GetOutputCount();
    outputNames.clear();
    outputShapes.clear();
    
    for (size_t i = 0; i < numOutputNodes; i++) {
        auto outputName = ortSession->GetOutputNameAllocated(i, *allocator);
        outputNames.push_back(outputName.get());
        
        auto outputTypeInfo = ortSession->GetOutputTypeInfo(i);
        auto outputTensorInfo = outputTypeInfo.GetTensorTypeAndShapeInfo();
        auto outputShape = outputTensorInfo.GetShape();
        outputShapes.push_back(outputShape);
    }
    
    std::cout << "[LocalModel] Model info loaded - Inputs: " << numInputNodes 
              << ", Outputs: " << numOutputNodes << std::endl;
}

bool LocalModelClient::isModelLoaded() const {
    return modelLoaded;
}

std::string LocalModelClient::getSQLQuery(const std::string& prompt) {
    if (!modelLoaded) {
        throw std::runtime_error("Model not loaded. Call loadModel() first.");
    }
    
    try {
        // Preprocess the input text
        std::vector<float> inputData = preprocessText(prompt);
        
        // Prepare input tensor
        std::vector<int64_t> inputShape = inputShapes[0]; // Assuming single input
        size_t inputSize = 1;
        for (int64_t dim : inputShape) {
            if (dim > 0) inputSize *= dim;
        }
        
        // Create input tensor
        auto inputTensor = Ort::Value::CreateTensor<float>(
            *memoryInfo, inputData.data(), inputSize, 
            inputShape.data(), inputShape.size()
        );
        
        // Run inference
        std::vector<const char*> inputNames_cstr;
        for (const auto& name : inputNames) {
            inputNames_cstr.push_back(name.c_str());
        }
        
        std::vector<const char*> outputNames_cstr;
        for (const auto& name : outputNames) {
            outputNames_cstr.push_back(name.c_str());
        }
        
        auto outputTensors = ortSession->Run(
            Ort::RunOptions{nullptr},
            inputNames_cstr.data(), &inputTensor, 1,
            outputNames_cstr.data(), outputNames.size()
        );
        
        // Extract output
        float* outputData = outputTensors[0].GetTensorMutableData<float>();
        size_t outputSize = outputTensors[0].GetTensorTypeAndShapeInfo().GetElementCount();
        
        std::vector<float> output(outputData, outputData + outputSize);
        
        // Postprocess output to SQL
        return postprocessOutput(output);
        
    } catch (const std::exception& e) {
        throw std::runtime_error("Model inference failed: " + std::string(e.what()));
    }
}

std::vector<float> LocalModelClient::preprocessText(const std::string& text) {
    // Simple tokenization and embedding
    SimpleTokenizer tokenizer(512); // Adjust max length based on your model
    std::vector<int> tokens = tokenizer.encode(text);
    
    // Convert tokens to float embeddings (simple one-hot encoding for demo)
    // You should replace this with your actual preprocessing pipeline
    std::vector<float> embeddings(512, 0.0f); // Assuming 512 max length
    
    for (size_t i = 0; i < tokens.size() && i < 512; ++i) {
        embeddings[i] = static_cast<float>(tokens[i]);
    }
    
    return embeddings;
}

std::string LocalModelClient::postprocessOutput(const std::vector<float>& output) {
    // Convert model output to SQL query
    // This is a simplified version - you'll need to adapt based on your model's output format
    
    SimpleTokenizer tokenizer(512);
    
    // Convert float outputs back to tokens (assuming classification output)
    std::vector<int> tokens;
    for (size_t i = 0; i < output.size(); ++i) {
        // Simple threshold-based conversion
        int token = static_cast<int>(output[i] + 0.5f);
        if (token > 0) {
            tokens.push_back(token);
        }
    }
    
    // Decode tokens to SQL
    std::string sql = tokenizer.decode(tokens);
    
    // Basic SQL validation and cleanup
    if (sql.empty()) {
        sql = "SELECT * FROM table_name LIMIT 10"; // Fallback query
    }
    
    // Ensure it starts with SELECT (for safety)
    std::transform(sql.begin(), sql.end(), sql.begin(), ::toupper);
    if (sql.find("SELECT") == std::string::npos) {
        sql = "SELECT * FROM table_name LIMIT 10";
    }
    
    return sql;
}

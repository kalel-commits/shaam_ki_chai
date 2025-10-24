#ifndef LOCALMODELCLIENT_H
#define LOCALMODELCLIENT_H

#include <string>
#include <vector>
#include <memory>

// Forward declarations for ONNX Runtime
namespace Ort {
    class Env;
    class Session;
    class SessionOptions;
    class AllocatorWithDefaultOptions;
    class MemoryInfo;
}

class LocalModelClient {
public:
    LocalModelClient(const std::string& modelPath);
    ~LocalModelClient();
    
    std::string getSQLQuery(const std::string& prompt);
    
    // Model management
    bool loadModel();
    bool isModelLoaded() const;
    
private:
    std::string modelPath;
    bool modelLoaded;
    
    // ONNX Runtime components
    std::unique_ptr<Ort::Env> ortEnv;
    std::unique_ptr<Ort::Session> ortSession;
    std::unique_ptr<Ort::SessionOptions> sessionOptions;
    std::unique_ptr<Ort::AllocatorWithDefaultOptions> allocator;
    std::unique_ptr<Ort::MemoryInfo> memoryInfo;
    
    // Model input/output info
    std::vector<std::string> inputNames;
    std::vector<std::string> outputNames;
    std::vector<std::vector<int64_t>> inputShapes;
    std::vector<std::vector<int64_t>> outputShapes;
    
    // Helper methods
    std::vector<float> preprocessText(const std::string& text);
    std::string postprocessOutput(const std::vector<float>& output);
    void initializeONNX();
    void getModelInfo();
    
    // Text preprocessing utilities
    std::string tokenizeText(const std::string& text);
    std::vector<int> textToTokens(const std::string& text);
    std::vector<float> tokensToEmbeddings(const std::vector<int>& tokens);
};

#endif // LOCALMODELCLIENT_H

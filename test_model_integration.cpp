#include "../include/LocalModelClient.h"
#include <iostream>
#include <string>

int main() {
    std::cout << "=== NLP2SQL Model Integration Test ===" << std::endl;
    
    // Test model path (you'll need to set this to your actual model path)
    std::string modelPath = "test_model.onnx";  // Replace with your model path
    
    try {
        // Test 1: Model Loading
        std::cout << "\n1. Testing model loading..." << std::endl;
        LocalModelClient client(modelPath);
        
        if (client.loadModel()) {
            std::cout << "✓ Model loaded successfully!" << std::endl;
        } else {
            std::cout << "✗ Failed to load model!" << std::endl;
            return 1;
        }
        
        // Test 2: Basic Inference
        std::cout << "\n2. Testing basic inference..." << std::endl;
        std::string testPrompt = "Show me all customers from France";
        
        try {
            std::string sql = client.getSQLQuery(testPrompt);
            std::cout << "✓ Inference successful!" << std::endl;
            std::cout << "Input: " << testPrompt << std::endl;
            std::cout << "Output SQL: " << sql << std::endl;
        } catch (const std::exception& e) {
            std::cout << "✗ Inference failed: " << e.what() << std::endl;
            return 1;
        }
        
        // Test 3: Multiple Queries
        std::cout << "\n3. Testing multiple queries..." << std::endl;
        std::vector<std::string> testQueries = {
            "How many employees work in each department?",
            "Show me the top 5 customers by order value",
            "What is the average salary by job title?"
        };
        
        for (const auto& query : testQueries) {
            try {
                std::string sql = client.getSQLQuery(query);
                std::cout << "✓ Query: " << query << std::endl;
                std::cout << "  SQL: " << sql << std::endl;
            } catch (const std::exception& e) {
                std::cout << "✗ Query failed: " << query << " - " << e.what() << std::endl;
            }
        }
        
        std::cout << "\n=== All tests completed! ===" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Test failed with error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}

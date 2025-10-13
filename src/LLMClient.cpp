#include "../include/LLMClient.h"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <curl/curl.h>
#include "nlohmann/json.hpp"
#include <algorithm> // For std::remove_if, std::min, std::max
#include <functional> // For std::ptr_fun

using json = nlohmann::json;

// Utility function to trim whitespace from the end of a string
static std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\n\r");
    if (std::string::npos == first) {
        return str;
    }
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, (last - first + 1));
}

// Callback function used by cURL to write response data
size_t LLMClient::writeCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

LLMClient::LLMClient(const std::string& apiKey) : apiKey(apiKey) {}

std::string LLMClient::getSQLQuery(const std::string& prompt) {
    // 1. Build the Gemini request payload
    // FIX: Corrected JSON array initialization to correctly create a nested object 
    // structure required by the Gemini API: "contents": [{"role": "user", "parts": [...]}]
    json requestBody = {
        {"contents", json::array({
            { // Start of the first (and only) content object: {"role": "user", ...}
                {"role", "user"},
                {"parts", json::array({
                    { // Start of the part object: {"text": "..."}
                        {"text", "You are a database assistant that converts natural language questions into a single, syntactically correct MySQL query. Only output the SQL query and nothing else. Do not use markdown formatting, explanations, or commentary. The SQL must be immediately executable. Your response MUST be only the SQL query. The question is based on the schema I provide.\n\n" + prompt}
                    } 
                })}
            } 
        })},
        
        {"generationConfig", { 
            {"temperature", 0.1},
            {"maxOutputTokens", 500}
        }}
    };
    
    std::string payload = requestBody.dump();
    
    // 2. Call the API
    std::string response = callAPI(payload);
    
    // 3. Parse the result
    return parseResponse(response);
}

std::string LLMClient::callAPI(const std::string& payload) {
    CURL* curl;
    CURLcode res;
    std::string readBuffer;

    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();
    
    if (curl) {
        // --- API Key Robustness ---
        // 1. Trim whitespace/newlines from API key (handles copy-paste issues)
        std::string trimmedApiKey = trim(apiKey);
        std::string url;
        char* escapedApiKey = nullptr;

        // 2. URL-escape the API key (handles illegal characters)
        escapedApiKey = curl_easy_escape(curl, trimmedApiKey.c_str(), trimmedApiKey.length());
        
        if (escapedApiKey) {
            url = "https://generativelanguage.googleapis.com/v1beta/models/gemini-2.5-flash:generateContent?key=" + std::string(escapedApiKey);
            curl_free(escapedApiKey);
        } else {
            // Fallback: use the trimmed key
            url = "https://generativelanguage.googleapis.com/v1beta/models/gemini-2.5-flash:generateContent?key=" + trimmedApiKey;
        }
        
        // --- DEBUG: Print the constructed URL and payload for verification ---
        std::cerr << "[DEBUG] Final API URL: " << url << std::endl;
        if (trimmedApiKey.empty()) {
            std::cerr << "[DEBUG] WARNING: API Key is EMPTY! This could cause cURL errors." << std::endl;
        }
        // FIX: Added parentheses around std::min to avoid macro conflict on MSVC
        std::cerr << "[DEBUG] Request Payload (First 80 chars): " << payload.substr(0, (std::min)((int)payload.length(), 80)) << "..." << std::endl;
        // --------------------------------------------------------------------------

        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload.c_str());
        
        // 3. Set POSTFIELDSIZE
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)payload.length());
        
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
        
        // This is often needed on Windows with MSVC builds
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L); 
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L); 
        
        res = curl_easy_perform(curl);
        
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);

        if (res != CURLE_OK) {
            throw std::runtime_error("cURL failed: " + std::string(curl_easy_strerror(res)));
        }
    } else {
        throw std::runtime_error("cURL initialization failed.");
    }
    
    curl_global_cleanup();
    return readBuffer;
}

std::string LLMClient::parseResponse(const std::string& jsonResponse) {
    try {
        json j = json::parse(jsonResponse);
        
        // Handle API errors or blocked content
        if (j.contains("error")) {
            std::string errorMsg = j["error"]["message"].get<std::string>();
            throw std::runtime_error("Gemini API Error: " + errorMsg);
        }
        
        // Extract content from the response
        if (j.contains("candidates") && j["candidates"].is_array() && !j["candidates"].empty()) {
            // Extract the text part from the first candidate
            std::string content = j["candidates"][0]["content"]["parts"][0]["text"].get<std::string>(); 
            
            // Clean up any extra whitespace/newlines
            content.erase(0, content.find_first_not_of(" \n\r\t"));
            content.erase(content.find_last_not_of(" \n\r\t") + 1);
            return content;
        }

        // FIX: Added parentheses around std::min to avoid macro conflict on MSVC
        throw std::runtime_error("Gemini response format unexpected or content was filtered. Full response: " + jsonResponse.substr(0, (std::min)((int)jsonResponse.length(), 200)) + "...");

    } catch (const json::parse_error& e) {
        // FIX: Added parentheses around std::min to avoid macro conflict on MSVC
        throw std::runtime_error("Failed to parse Gemini JSON response: " + std::string(e.what()) + ". Received: " + jsonResponse.substr(0, (std::min)((int)jsonResponse.length(), 200)) + "...");
    }
}

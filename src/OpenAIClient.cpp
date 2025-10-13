#include "../include/OpenAIClient.h"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <curl/curl.h>
#include "nlohmann/json.hpp"

using json = nlohmann::json;

OpenAIClient::OpenAIClient(const std::string& apiKey) : apiKey(apiKey) {}

std::string OpenAIClient::getSQLQuery(const std::string& prompt) {
    json requestBody = {
        {"model", "gpt-3.5-turbo"},
        {"messages", json::array({
            {"role", "system", "content", "You are a database assistant that converts natural language questions into syntactically correct SQL queries for a MySQL database. Only output the SQL query and nothing else. Do not use markdown formatting. Do not include any explanation or commentary. The SQL must be immediately executable."},
            {"role", "user", "content", prompt}
        })},
        {"max_tokens", 500},
        {"temperature", 0.1}
    };
    
    std::string payload = requestBody.dump();
    
    std::string response = callAPI(payload);
    
    return parseResponse(response);
}

std::string OpenAIClient::callAPI(const std::string& payload) {
    CURL* curl;
    CURLcode res;
    std::string readBuffer;

    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();
    
    if (curl) {
        struct curl_slist* headers = nullptr;
        
        std::string authHeader = "Authorization: Bearer " + apiKey;
        headers = curl_slist_append(headers, authHeader.c_str());
        headers = curl_slist_append(headers, "Content-Type: application/json");
        
        curl_easy_setopt(curl, CURLOPT_URL, "https://api.openai.com/v1/chat/completions");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload.c_str());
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
    }
    
    curl_global_cleanup();
    return readBuffer;
}

std::string OpenAIClient::parseResponse(const std::string& jsonResponse) {
    try {
        json j = json::parse(jsonResponse);
        
        // Handle API errors
        if (j.contains("error")) {
            std::string errorMsg = j["error"]["message"].get<std::string>();
            throw std::runtime_error("OpenAI API Error: " + errorMsg);
        }

        // Extract content from the first choice
        if (j.contains("choices") && j["choices"].is_array() && !j["choices"].empty()) {
            std::string content = j["choices"][0]["message"]["content"].get<std::string>();
            // Remove potential leading/trailing whitespace or newlines added by the model
            content.erase(0, content.find_first_not_of(" \n\r\t"));
            content.erase(content.find_last_not_of(" \n\r\t") + 1);
            return content;
        }

        throw std::runtime_error("OpenAI response format unexpected.");

    } catch (const json::parse_error& e) {
        throw std::runtime_error("Failed to parse OpenAI JSON response: " + std::string(e.what()));
    }
}

size_t OpenAIClient::writeCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

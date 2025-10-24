#include "../include/T5ServerClient.h"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <curl/curl.h>
#include "nlohmann/json.hpp"

using json = nlohmann::json;

size_t T5ServerClient::writeCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

T5ServerClient::T5ServerClient(const std::string& serverUrl) : serverUrl(serverUrl) {
    // Initialize libcurl (if not already done)
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

T5ServerClient::~T5ServerClient() {
    curl_global_cleanup();
}

bool T5ServerClient::isServerHealthy() {
    try {
        std::string response = callAPI("/health", "");
        json j = json::parse(response);
        return j.contains("status") && j["status"] == "healthy";
    } catch (...) {
        return false;
    }
}

std::string T5ServerClient::getSQLQuery(const std::string& prompt) {
    // Build JSON payload
    json payload = {{"prompt", prompt}};
    
    // Call the server
    std::string response = callAPI("/predict", payload.dump());
    
    // Parse response
    json j = json::parse(response);
    
    if (j.contains("error")) {
        throw std::runtime_error("Server error: " + j["error"].get<std::string>());
    }
    
    if (!j.contains("sql")) {
        throw std::runtime_error("Invalid response format");
    }
    
    return j["sql"].get<std::string>();
}

std::string T5ServerClient::callAPI(const std::string& endpoint, const std::string& payload) {
    CURL* curl;
    CURLcode res;
    std::string readBuffer;
    
    curl = curl_easy_init();
    
    if (curl) {
        std::string url = serverUrl + endpoint;
        
        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        
        if (!payload.empty()) {
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload.c_str());
            curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)payload.length());
        }
        
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
        
        // Disable SSL verification for localhost
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
        
        res = curl_easy_perform(curl);
        
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        
        if (res != CURLE_OK) {
            throw std::runtime_error("cURL failed: " + std::string(curl_easy_strerror(res)));
        }
    } else {
        throw std::runtime_error("cURL initialization failed");
    }
    
    return readBuffer;
}

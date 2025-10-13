#ifndef OPENAICLIENT_H
#define OPENAICLIENT_H

#include <string>

class OpenAIClient {
public:
    OpenAIClient(const std::string& apiKey);
    std::string getSQLQuery(const std::string& prompt);

private:
    std::string apiKey;
    std::string callAPI(const std::string& payload);
    std::string parseResponse(const std::string& jsonResponse);
    static size_t writeCallback(void* contents, size_t size, size_t nmemb, void* userp);
};

#endif // OPENAICLIENT_H

#ifndef T5SERVERCLIENT_H
#define T5SERVERCLIENT_H

#include <string>

class T5ServerClient {
public:
    T5ServerClient(const std::string& serverUrl = "http://127.0.0.1:5000");
    ~T5ServerClient();
    
    std::string getSQLQuery(const std::string& prompt);
    bool isServerHealthy();
    
private:
    std::string serverUrl;
    std::string callAPI(const std::string& endpoint, const std::string& payload);
    static size_t writeCallback(void* contents, size_t size, size_t nmemb, void* userp);
};

#endif // T5SERVERCLIENT_H

#ifndef NL2SQLAGENT_H
#define NL2SQLAGENT_H

#include <string>
#include <memory>
#include <vector>

class DatabaseManager;
class LocalModelClient;
class T5ServerClient;
class PromptBuilder;

class NL2SQLAgent {
public:
    NL2SQLAgent(const std::string& dbHost,
                const std::string& dbUser,
                const std::string& dbPass,
                const std::string& dbName,
                const std::string& modelPath = "",
                const std::string& serverUrl = ""); // Optional T5 server URL
    
    ~NL2SQLAgent();

    void processQuestion(const std::string& question);
    std::vector<std::string> listDatabases();
    void useSchema(const std::string& schema);
    std::string getCurrentSchema();

private:
    std::unique_ptr<DatabaseManager> dbManager;
    std::unique_ptr<LocalModelClient> localModelClient;
    std::unique_ptr<T5ServerClient> t5ServerClient;
    std::unique_ptr<PromptBuilder> promptBuilder;
    
    bool useLocalModel;
    bool useT5Server;
    std::string modelPath;
    std::string t5ServerUrl;

    void executeSQLAndPrint(const std::string& sqlQuery);
};

#endif // NL2SQLAGENT_H

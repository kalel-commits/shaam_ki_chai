#ifndef NL2SQLAGENT_H
#define NL2SQLAGENT_H

#include <string>
#include <memory>
#include <vector>

class DatabaseManager;
class LLMClient;
class PromptBuilder;

class NL2SQLAgent {
public:
    NL2SQLAgent(const std::string& apiKey,
                const std::string& dbHost,
                const std::string& dbUser,
                const std::string& dbPass,
                const std::string& dbName);
    
    ~NL2SQLAgent();

    void processQuestion(const std::string& question);
    std::vector<std::string> listDatabases();
    void useSchema(const std::string& schema);
    std::string getCurrentSchema();

private:
    std::unique_ptr<DatabaseManager> dbManager;
    std::unique_ptr<LLMClient> openAIClient;
    std::unique_ptr<PromptBuilder> promptBuilder;

    void executeSQLAndPrint(const std::string& sqlQuery);
};

#endif // NL2SQLAGENT_H

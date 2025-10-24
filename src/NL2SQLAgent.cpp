#include "../include/NL2SQLAgent.h"
#include "../include/DatabaseManager.h"
#include "../include/LLMClient.h"
#include "../include/LocalModelClient.h"
#include "../include/T5ServerClient.h"
#include "../include/PromptBuilder.h"
#include <iostream>

NL2SQLAgent::NL2SQLAgent(const std::string& dbHost,
                         const std::string& dbUser,
                         const std::string& dbPass,
                         const std::string& dbName,
                         const std::string& modelPath,
                         const std::string& serverUrl) 
    : useLocalModel(!modelPath.empty()), useT5Server(!serverUrl.empty()), 
      modelPath(modelPath), t5ServerUrl(serverUrl) {
    
    dbManager = std::make_unique<DatabaseManager>(dbHost, dbUser, dbPass, dbName);
    promptBuilder = std::make_unique<PromptBuilder>(dbManager->getSchema());
    
    if (useT5Server) {
        std::cout << "[Agent] Initializing with T5 server: " << serverUrl << std::endl;
        t5ServerClient = std::make_unique<T5ServerClient>(serverUrl);
        
        if (!t5ServerClient->isServerHealthy()) {
            throw std::runtime_error("T5 server not available");
        } else {
            std::cout << "[Agent] T5 server connection successful!" << std::endl;
        }
    } else if (useLocalModel) {
        std::cout << "[Agent] Initializing with local model: " << modelPath << std::endl;
        localModelClient = std::make_unique<LocalModelClient>(modelPath);
        
        if (!localModelClient->loadModel()) {
            throw std::runtime_error("Local model failed to load");
        } else {
            std::cout << "[Agent] Local model loaded successfully!" << std::endl;
        }
    } else {
        throw std::runtime_error("No T5 server or local model configured");
    }
}

NL2SQLAgent::~NL2SQLAgent() = default;

void NL2SQLAgent::processQuestion(const std::string& question) {
    std::cout << "\n[Agent] Thinking...\n";
    
    // 1. Build the prompt including the DB schema and user question
    std::string prompt = promptBuilder->buildPrompt(question);
    
    // 2. Get SQL query from T5 server or local model
    std::string sqlQuery;
    if (useT5Server && t5ServerClient) {
        sqlQuery = t5ServerClient->getSQLQuery(prompt);
        std::cout << "\n[Agent] Generated SQL (T5 Server):\n" << sqlQuery << "\n";
    } else if (useLocalModel && localModelClient) {
        sqlQuery = localModelClient->getSQLQuery(prompt);
        std::cout << "\n[Agent] Generated SQL (Local Model):\n" << sqlQuery << "\n";
    } else {
        throw std::runtime_error("No model client available");
    }
    
    // 3. Execute the SQL query and print results
    executeSQLAndPrint(sqlQuery);
}

std::vector<std::string> NL2SQLAgent::listDatabases() {
    return dbManager->listDatabases();
}

void NL2SQLAgent::useSchema(const std::string& schema) {
    dbManager->useSchema(schema);
    // refresh prompt builder with new schema
    promptBuilder = std::make_unique<PromptBuilder>(dbManager->getSchema());
}

std::string NL2SQLAgent::getCurrentSchema() {
    return dbManager->getCurrentSchema();
}

void NL2SQLAgent::executeSQLAndPrint(const std::string& sqlQuery) {
    try {
        dbManager->executeAndPrint(sqlQuery);
    } catch (const std::exception& e) {
        std::cerr << "\n[Error] Database execution failed: " << e.what() << std::endl;
    }
}

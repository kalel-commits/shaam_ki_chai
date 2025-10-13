#include "../include/NL2SQLAgent.h"
#include "../include/DatabaseManager.h"
#include "../include/LLMClient.h"
#include "../include/PromptBuilder.h"
#include <iostream>

NL2SQLAgent::NL2SQLAgent(const std::string& apiKey,
                         const std::string& dbHost,
                         const std::string& dbUser,
                         const std::string& dbPass,
                         const std::string& dbName) {
    
    dbManager = std::make_unique<DatabaseManager>(dbHost, dbUser, dbPass, dbName);
    openAIClient = std::make_unique<LLMClient>(apiKey);
    promptBuilder = std::make_unique<PromptBuilder>(dbManager->getSchema());
}

NL2SQLAgent::~NL2SQLAgent() = default;

void NL2SQLAgent::processQuestion(const std::string& question) {
    std::cout << "\n[Agent] Thinking...\n";
    
    // 1. Build the prompt including the DB schema and user question
    std::string prompt = promptBuilder->buildPrompt(question);
    
    // 2. Call OpenAI to get the SQL query
    std::string sqlQuery = openAIClient->getSQLQuery(prompt);
    
    std::cout << "\n[Agent] Generated SQL:\n" << sqlQuery << "\n";
    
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

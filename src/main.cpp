#include "../include/NL2SQLAgent.h"
#include <iostream>
#include <cstdlib> // For std::getenv
#include <stdexcept>
#include <iomanip>
#include <string>
#include <vector>

// No API key is required - T5-only mode

int main() {
    std::cout << "--- NL2SQL Agent Initializing ---" << std::endl;

    try {
        // --- Model-Only Configuration (no API key required) ---

        // --- Database Configuration ---
        const std::string DB_HOST = "127.0.0.1:33060"; 
        const std::string DB_USER = "root";                 
        const std::string DB_NAME = "classicmodels";        
        
        // Read DB password from environment for security (do not hard-code secrets in source)
        const char* dbPassEnv = std::getenv("DB_PASS");
        if (dbPassEnv == nullptr || std::string(dbPassEnv).empty()) {
            std::cerr << "FATAL: Environment variable DB_PASS not set.\n";
            std::cerr << "Set it in PowerShell before running, e.g.: $env:DB_PASS = Prajwal@2006" << std::endl;
            return 1;
        }
        const std::string DB_PASS = std::string(dbPassEnv);

        // --- Model Configuration ---
        // Check for T5 server URL (preferred for T5 models)
        const char* t5ServerEnv = std::getenv("T5_SERVER_URL");
        std::string t5ServerUrl = t5ServerEnv ? std::string(t5ServerEnv) : "";
        
        // Check for local model path (optional)
        const char* modelPathEnv = std::getenv("MODEL_PATH");
        std::string modelPath = modelPathEnv ? std::string(modelPathEnv) : "";
        
        if (!t5ServerUrl.empty()) {
            std::cout << "[Config] Using T5 server: " << t5ServerUrl << std::endl;
        } else if (!modelPath.empty()) {
            std::cout << "[Config] Using local model from: " << modelPath << std::endl;
        } else {
            std::cout << "[Config] Using API client (Gemini). Set T5_SERVER_URL or MODEL_PATH to use local model." << std::endl;
        }

        NL2SQLAgent agent(DB_HOST, DB_USER, DB_PASS, DB_NAME, modelPath, t5ServerUrl);

        std::cout << "\nAgent setup successful." << std::endl;

        // Interactive database selection: list databases and let the user choose
        std::vector<std::string> dbs = agent.listDatabases();
        if (!dbs.empty()) {
            std::cout << "Available databases:" << std::endl;
            for (size_t i = 0; i < dbs.size(); ++i) {
                std::cout << "  [" << i << "] " << dbs[i] << std::endl;
            }

            std::cout << "Select a database by number or name (press Enter to keep '" << agent.getCurrentSchema() << "'): ";
            std::string choice;
            if (std::getline(std::cin, choice)) {
                if (!choice.empty()) {
                    bool used = false;
                    // try parse as index
                    try {
                        size_t idx = std::stoul(choice);
                        if (idx < dbs.size()) {
                            agent.useSchema(dbs[idx]);
                            used = true;
                        }
                    } catch (...) {
                        // not an index; try as name
                    }

                    if (!used) {
                        // try exact name match
                        for (const auto &d : dbs) {
                            if (d == choice) {
                                agent.useSchema(d);
                                used = true;
                                break;
                            }
                        }
                        if (!used) {
                            std::cerr << "Warning: could not select '" << choice << "', keeping '" << agent.getCurrentSchema() << "'" << std::endl;
                        }
                    }
                }
            }

            std::cout << "Enter 'quit' to exit. Ask questions about the selected database now." << std::endl;
        }

        std::string question;
        while (true) {
            std::cout << "Q > ";
            if (!std::getline(std::cin, question)) {
                break;
            }

            if (question == "quit") {
                break;
            }
            if (question.empty()) {
                continue;
            }

            agent.processQuestion(question);
        }

    } catch (const std::exception& e) {
        std::cerr << "\nFatal Error: " << e.what() << std::endl;
        std::cerr << "Troubleshooting: 1. MySQL X Plugin running? 2. DB_PASS in main.cpp correct? 3. API Key set and active (quota)?" << std::endl;
        return 1;
    }

    std::cout << "Exiting NL2SQL Agent. Goodbye!" << std::endl;
    return 0;
}
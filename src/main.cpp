#include "../include/NL2SQLAgent.h"
#include <iostream>
#include <cstdlib> // For std::getenv
#include <stdexcept>
#include <iomanip>
#include <string>
#include <vector>

// Function to get API Key - only checks for GEMINI_API_KEY
std::string getAPIKey() {
    const char* geminiKey = std::getenv("GEMINI_API_KEY");
    if (geminiKey != nullptr && !std::string(geminiKey).empty()) {
        std::cout << "[Config] Using API Key from GEMINI_API_KEY." << std::endl;
        return std::string(geminiKey);
    }

    // NOTE: Fallback removed to ensure only the correct Gemini key is used.
    throw std::runtime_error("API key not set. Please set the GEMINI_API_KEY environment variable. The client is configured for the Gemini API.");
}

int main() {
    std::cout << "--- NL2SQL Agent Initializing ---" << std::endl;

    try {
        // --- API Key Configuration ---
        const std::string API_KEY = getAPIKey();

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


        NL2SQLAgent agent(API_KEY, DB_HOST, DB_USER, DB_PASS, DB_NAME);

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
#include "../include/PromptBuilder.h"
#include <sstream>

PromptBuilder::PromptBuilder(const std::string& dbSchema) : schema(dbSchema) {}

std::string PromptBuilder::buildPrompt(const std::string& userQuestion) {
    std::stringstream prompt;
    
    prompt << "Convert the following user question into a single, syntactically correct MySQL query. "
           << "The query should only select the necessary columns to answer the question, do not select every column.\n"
           << "Database Schema:\n" << schema << "\n"
           << "User Question:\n" << userQuestion;
           
    return prompt.str();
}

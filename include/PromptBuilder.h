#ifndef PROMPTBUILDER_H
#define PROMPTBUILDER_H

#include <string>

class PromptBuilder {
public:
    PromptBuilder(const std::string& dbSchema);
    std::string buildPrompt(const std::string& userQuestion);

private:
    std::string schema;
};

#endif // PROMPTBUILDER_H

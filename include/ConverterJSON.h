#ifndef SEARCH_ENGINE_CONVERTERJSON_H
#define SEARCH_ENGINE_CONVERTERJSON_H

#include <nlohmann/json_fwd.hpp>
#include <string>
#include <utility>
#include <vector>

using Answers = std::vector<std::vector<std::pair<int, float>>>;

class ConverterJSON
{
public:
    ConverterJSON() = default;
    std::string GetName();
    std::vector<std::string> GetTextDocuments();
    int GetResponsesLimit();
    std::vector<std::string> GetRequests();
    void putAnswers(Answers answers);

private:
    nlohmann::json ReadConfig();
};

#endif

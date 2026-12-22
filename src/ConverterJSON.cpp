#include "ConverterJSON.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <nlohmann/json.hpp>
#include <sstream>
#include <stdexcept>

nlohmann::json ConverterJSON::ReadConfig()
{
    std::ifstream in("config.json");

    if (!in)
    {
        throw std::runtime_error("config file is missing");
    }

    in >> std::ws;

    if (in.eof())
    {
        throw std::runtime_error("config file is empty");
    }

    nlohmann::json data;
    in >> data;

    if (!data.contains("config") || !data.at("config").is_object())
    {
        throw std::runtime_error("config file is empty");
    }

    const auto& config = data.at("config");

    if (config.contains("version") && config.at("version") != "1.0")
    {
        throw std::runtime_error("config.json has incorrect file version");
    }

    return data;
}

std::string ConverterJSON::GetName()
{
    nlohmann::json data = ReadConfig();
    return data.at("config").at("name").get<std::string>();
}

int ConverterJSON::GetResponsesLimit()
{
    nlohmann::json data = ReadConfig();
    const auto& config = data.at("config");

    if (!config.contains("max_responses"))
    {
        return 5;
    }

    const auto& limit = config.at("max_responses");

    if (!limit.is_number_integer() || limit < 1 || limit > std::numeric_limits<int>::max())
    {
        throw std::runtime_error("max_responses must be a positive integer");
    }

    return limit.get<int>();
}

std::vector<std::string> ConverterJSON::GetTextDocuments()
{
    nlohmann::json data = ReadConfig();
    const auto& files = data.at("files");

    if (!files.is_array())
    {
        throw std::runtime_error("files must be an array");
    }

    std::vector<std::string> documents(files.size());

    for (std::size_t i = 0; i < files.size(); ++i)
    {
        std::string path = files[i].get<std::string>();
        std::ifstream in(path);

        if (!in)
        {
            std::cerr << "File not found: " << path << '\n';

            continue;
        }

        std::ostringstream buffer;
        buffer << in.rdbuf();
        documents[i] = buffer.str();
    }

    return documents;
}

std::vector<std::string> ConverterJSON::GetRequests()
{
    std::ifstream in("requests.json");

    if (!in)
    {
        throw std::runtime_error("requests file is missing");
    }

    nlohmann::json data;
    in >> data;

    return data.at("requests").get<std::vector<std::string>>();
}

void ConverterJSON::putAnswers(Answers answers)
{
    nlohmann::json data = {{"answers", nlohmann::json::object()}};

    for (std::size_t i = 0; i < answers.size(); ++i)
    {
        std::ostringstream key;
        key << "request" << std::setfill('0') << std::setw(3) << i + 1;

        auto& answer = data["answers"][key.str()];
        answer["result"] = answers[i].empty() ? "false" : "true";

        for (const auto& [doc_id, rank] : answers[i])
        {
            answer["relevance"].push_back({{"docid", doc_id}, {"rank", rank}});
        }
    }

    std::ofstream out("answers.json");

    if (!out)
    {
        throw std::runtime_error("cannot open answers.json");
    }

    out << data.dump(2) << '\n';
    out.close();

    if (!out)
    {
        throw std::runtime_error("cannot write answers.json");
    }
}

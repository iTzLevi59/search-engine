#include "ConverterJSON.h"
#include "SearchServer.h"
#include <gtest/gtest.h>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <fstream>
#include <filesystem>
#include <chrono>

using Results = std::vector<std::vector<RelativeIndex>>;

TEST(TestCaseInvertedIndex, TestBasic)
{
    InvertedIndex index;
    index.UpdateDocumentBase({"london is the capital of great britain",
                              "big ben is the nickname for the Great bell of the striking clock"});
    EXPECT_EQ(index.GetWordCount("london"), (std::vector<Entry>{{0, 1}}));
    EXPECT_EQ(index.GetWordCount("the"), (std::vector<Entry>{{0, 1}, {1, 3}}));
}

TEST(TestCaseInvertedIndex, TestBasic2)
{
    InvertedIndex index;
    index.UpdateDocumentBase({"milk milk milk milk water water", "milk water water",
                              "milk milk milk milk milk water water water water water",
                              "americano cappuccino"});
    EXPECT_EQ(index.GetWordCount("milk"), (std::vector<Entry>{{0, 4}, {1, 1}, {2, 5}}));
    EXPECT_EQ(index.GetWordCount("water"), (std::vector<Entry>{{0, 2}, {1, 2}, {2, 5}}));
    EXPECT_EQ(index.GetWordCount("cappuccino"), (std::vector<Entry>{{3, 1}}));
}

TEST(TestCaseInvertedIndex, TestInvertedIndexMissingWord)
{
    InvertedIndex index;
    index.UpdateDocumentBase({"abcdefghijkl", "statement"});
    EXPECT_TRUE(index.GetWordCount("m").empty());
    EXPECT_EQ(index.GetWordCount("statement"), (std::vector<Entry>{{1, 1}}));
    index.UpdateDocumentBase({});
    EXPECT_TRUE(index.GetWordCount("statement").empty());
}

TEST(TestCaseSearchServer, TestSimple)
{
    InvertedIndex index;
    index.UpdateDocumentBase({"milk milk milk milk water water water", "milk water water",
                              "milk milk milk milk milk water water water water water",
                              "americano cappuccino"});
    SearchServer server(index);
    EXPECT_EQ(server.search({"milk water", "sugar"}), (Results{{{2, 1}, {0, 0.7f}, {1, 0.3f}}, {}}));
}

TEST(TestCaseSearchServer, TestTop5)
{
    InvertedIndex index;
    index.UpdateDocumentBase({
        "london is the capital of great britain", "paris is the capital of france",
        "berlin is the capital of germany", "rome is the capital of italy",
        "madrid is the capital of spain", "lisboa is the capital of portugal",
        "bern is the capital of switzerland", "moscow is the capital of russia",
        "kiev is the capital of ukraine", "minsk is the capital of belarus",
        "astana is the capital of kazakhstan", "beijing is the capital of china",
        "tokyo is the capital of japan", "bangkok is the capital of thailand",
        "welcome to moscow the capital of russia the third rome",
        "amsterdam is the capital of netherlands", "helsinki is the capital of finland",
        "oslo is the capital of norway", "stockholm is the capital of sweden",
        "riga is the capital of latvia", "tallinn is the capital of estonia",
        "warsaw is the capital of poland"});
    const std::vector<std::string> queries{"moscow is the capital of russia"};
    SearchServer strict(index);
    EXPECT_EQ(strict.search(queries), (Results{{{7, 1}}}));

    SearchServer partial(index, 5, MatchMode::Any);
    const float rank = 4.0f / 6;
    EXPECT_EQ(partial.search(queries), (Results{{{7, 1}, {14, 1}, {0, rank}, {1, rank}, {2, rank}}}));
    EXPECT_EQ(partial.GetResultCounts().at(0), 22u);
}

TEST(TestCaseSearchServer, UniqueWordsAndLimit)
{
    InvertedIndex index;
    index.UpdateDocumentBase({"milk milk water", "milk water water", "milk"});
    SearchServer server(index, 1);
    EXPECT_EQ(server.search({"water  water milk", "milk tea", ""}), (Results{{{0, 1}}, {}, {}}));
    EXPECT_EQ(server.GetResultCounts(), (std::vector<std::size_t>{2, 0, 0}));
}

class TemporaryDirectory
{
    const std::filesystem::path original = std::filesystem::current_path();
    const std::filesystem::path path = std::filesystem::temp_directory_path() /
        ("search-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
public:
    TemporaryDirectory()
    {
        if (!std::filesystem::create_directory(path))
        {
            throw std::runtime_error("Cannot create test directory");
        }
        std::filesystem::current_path(path);
    }
    ~TemporaryDirectory()
    {
        std::error_code error;
        std::filesystem::current_path(original, error);
        std::filesystem::remove_all(path, error);
    }
};

TEST(ConverterJSON, ReadAndWrite)
{
    TemporaryDirectory directory;
    std::ofstream("config.json") << R"({"config":{},"files":["first.txt","missing.txt","third.txt"]})";
    std::ofstream("first.txt") << "milk";
    std::ofstream("third.txt") << "water";
    std::ofstream("requests.json") << R"({"requests":["milk water","sugar","coffee"]})";
    ConverterJSON converter;
    EXPECT_EQ(converter.GetResponsesLimit(), 5);
    EXPECT_EQ(converter.GetTextDocuments(), (std::vector<std::string>{"milk", "", "water"}));
    EXPECT_EQ(converter.GetRequests(), (std::vector<std::string>{"milk water", "sugar", "coffee"}));
    converter.putAnswers({{{1, 1}, {0, 0.75f}}, {{0, 1}}, {}});
    std::ifstream in("answers.json");
    nlohmann::json result;
    in >> result;
    EXPECT_EQ(result, nlohmann::json::parse(R"({"answers":{
        "request001":{"result":"true","relevance":[{"docid":1,"rank":1},{"docid":0,"rank":0.75}]},
        "request002":{"result":"true","relevance":[{"docid":0,"rank":1}]},
        "request003":{"result":"false"}}})"));
}

TEST(ConverterJSON, InvalidConfiguration)
{
    TemporaryDirectory directory;
    ConverterJSON converter;
    EXPECT_THROW(converter.GetResponsesLimit(), std::runtime_error);
    std::ofstream("config.json") << "  ";
    EXPECT_THROW(converter.GetResponsesLimit(), std::runtime_error);
    std::ofstream("config.json") << "{}";
    EXPECT_THROW(converter.GetResponsesLimit(), std::runtime_error);
    std::ofstream("config.json") << R"({"config":{"version":"0.1"}})";
    EXPECT_THROW(converter.GetResponsesLimit(), std::runtime_error);
    std::ofstream("config.json") << R"({"config":{"max_responses":-1}})";
    EXPECT_THROW(converter.GetResponsesLimit(), std::runtime_error);
    std::ofstream("config.json") << R"({"config":{"max_responses":2.5}})";
    EXPECT_THROW(converter.GetResponsesLimit(), std::runtime_error);
    std::ofstream("config.json") << R"({"config":{"name":"Test","max_responses":2}})";
    EXPECT_EQ(converter.GetResponsesLimit(), 2);
    EXPECT_EQ(converter.GetName(), "Test");
    EXPECT_THROW(converter.GetRequests(), std::runtime_error);
}

TEST(ConverterJSON, ReplaceAnswers)
{
    TemporaryDirectory directory;
    ConverterJSON converter;
    converter.putAnswers(Answers(1000));
    {
        std::ifstream input("answers.json");
        auto data = nlohmann::json::parse(input);
        EXPECT_EQ(data.at("answers").size(), 1000u);
        EXPECT_EQ(data.at("answers").at("request010").at("result"), "false");
        EXPECT_EQ(data.at("answers").at("request1000").at("result"), "false");
    }
    converter.putAnswers({});
    std::ifstream input("answers.json");
    EXPECT_EQ(nlohmann::json::parse(input), nlohmann::json::parse(R"({"answers":{}})"));
}

TEST(TestCaseSearchServer, AllWordsAndRepeatedSearch)
{
    InvertedIndex index;
    index.UpdateDocumentBase({"milk milk water sugar", "milk water water water", "water tea tea"});
    SearchServer server(index);
    const Results expected{{{1, 1}, {0, 0.75f}}, {{0, 1}}, {}};
    EXPECT_EQ(server.search({"milk water", "sugar", "coffee"}), expected);
    EXPECT_EQ(server.GetResultCounts(), (std::vector<std::size_t>{2, 1, 0}));
    index.UpdateDocumentBase({"tea", "", "tea tea"});
    EXPECT_EQ(server.search({"tea"}), (Results{{{2, 1}, {0, 0.5f}}}));
    EXPECT_EQ(server.GetResultCounts(), (std::vector<std::size_t>{2}));
}

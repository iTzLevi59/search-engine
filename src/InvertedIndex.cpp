#include "InvertedIndex.h"

#include <algorithm>
#include <functional>
#include <future>
#include <sstream>
#include <thread>

using WordCounts = std::map<std::string, std::size_t>;

static WordCounts CountWords(const std::string& text)
{
    std::istringstream input(text);
    std::string word;
    WordCounts counts;

    while (input >> word)
    {
        ++counts[word];
    }

    return counts;
}

void InvertedIndex::UpdateDocumentBase(std::vector<std::string> input_docs)
{
    const std::size_t thread_count = std::max(1u, std::thread::hardware_concurrency());
    std::map<std::string, std::vector<Entry>> dictionary;

    for (std::size_t first = 0; first < input_docs.size(); first += thread_count)
    {
        std::size_t end = std::min(first + thread_count, input_docs.size());
        std::vector<std::future<WordCounts>> tasks;
        tasks.reserve(end - first);

        for (std::size_t i = first; i < end; ++i)
        {
            tasks.push_back(std::async(std::launch::async, CountWords, std::cref(input_docs[i])));
        }

        for (std::size_t i = 0; i < tasks.size(); ++i)
        {
            std::size_t doc_id = first + i;
            WordCounts counts = tasks[i].get();

            for (const auto& [word, count] : counts)
            {
                dictionary[word].push_back({doc_id, count});
            }
        }
    }

    freq_dictionary.swap(dictionary);
}

std::vector<Entry> InvertedIndex::GetWordCount(const std::string& word) const
{
    auto it = freq_dictionary.find(word);

    if (it == freq_dictionary.end())
    {
        return {};
    }

    return it->second;
}

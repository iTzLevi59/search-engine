#include "SearchServer.h"

#include <algorithm>
#include <map>
#include <set>
#include <sstream>
#include <utility>

struct WordInfo
{
    std::vector<Entry> entries;
    std::size_t frequency = 0;
};

static std::vector<WordInfo> PrepareWords(const InvertedIndex& index, const std::string& query)
{
    std::istringstream input(query);
    std::set<std::string> unique_words;
    std::vector<WordInfo> words;
    std::string word;

    while (input >> word)
    {
        if (!unique_words.insert(word).second)
        {
            continue;
        }

        WordInfo info;
        info.entries = index.GetWordCount(word);

        for (const Entry& entry : info.entries)
        {
            info.frequency += entry.count;
        }

        words.push_back(std::move(info));
    }

    std::sort(words.begin(), words.end(), [](const WordInfo& left, const WordInfo& right)
    {
        return left.frequency < right.frequency;
    });

    return words;
}

static std::vector<Entry> ScoreDocuments(const std::vector<WordInfo>& words, MatchMode mode)
{
    std::map<std::size_t, std::size_t> scores;

    for (std::size_t i = 0; i < words.size(); ++i)
    {
        if (i == 0 || mode == MatchMode::Any)
        {
            for (const Entry& entry : words[i].entries)
            {
                scores[entry.doc_id] += entry.count;
            }
        }
        else
        {
            std::map<std::size_t, std::size_t> matches;

            for (const Entry& entry : words[i].entries)
            {
                auto it = scores.find(entry.doc_id);

                if (it != scores.end())
                {
                    matches[entry.doc_id] = it->second + entry.count;
                }
            }

            scores.swap(matches);
        }

        if (scores.empty() && mode == MatchMode::All)
        {
            return {};
        }
    }

    std::vector<Entry> documents;
    documents.reserve(scores.size());

    for (const auto& [doc_id, score] : scores)
    {
        documents.push_back({doc_id, score});
    }

    std::sort(documents.begin(), documents.end(), [](const Entry& left, const Entry& right)
    {
        if (left.count == right.count)
        {
            return left.doc_id < right.doc_id;
        }

        return left.count > right.count;
    });

    return documents;
}

SearchServer::SearchServer(InvertedIndex& index, std::size_t limit, MatchMode mode)
    : index(index), limit(limit), mode(mode)
{
}

std::vector<std::vector<RelativeIndex>> SearchServer::search(const std::vector<std::string>& queries)
{
    result_counts.clear();
    std::vector<std::vector<RelativeIndex>> results(queries.size());

    for (std::size_t i = 0; i < queries.size(); ++i)
    {
        auto words = PrepareWords(index, queries[i]);
        auto documents = ScoreDocuments(words, mode);
        result_counts.push_back(documents.size());

        if (documents.empty())
        {
            continue;
        }

        std::size_t count = std::min(limit, documents.size());
        float max_score = static_cast<float>(documents[0].count);

        for (std::size_t j = 0; j < count; ++j)
        {
            float rank = documents[j].count / max_score;
            results[i].push_back({documents[j].doc_id, rank});
        }
    }

    return results;
}

const std::vector<std::size_t>& SearchServer::GetResultCounts() const
{
    return result_counts;
}

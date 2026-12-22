#ifndef SEARCH_ENGINE_SEARCHSERVER_H
#define SEARCH_ENGINE_SEARCHSERVER_H

#include "InvertedIndex.h"

struct RelativeIndex
{
    std::size_t doc_id;
    float rank;

    bool operator==(const RelativeIndex& other) const
    {
        return doc_id == other.doc_id && rank == other.rank;
    }
};

enum class MatchMode
{
    All,
    Any
};

class SearchServer
{
public:
    explicit SearchServer(InvertedIndex& index, std::size_t limit = 5, MatchMode mode = MatchMode::All);

    std::vector<std::vector<RelativeIndex>> search(const std::vector<std::string>& queries);
    const std::vector<std::size_t>& GetResultCounts() const;

private:
    const InvertedIndex& index;
    std::size_t limit;
    MatchMode mode;
    std::vector<std::size_t> result_counts;
};

#endif

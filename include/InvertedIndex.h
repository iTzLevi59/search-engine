#ifndef SEARCH_ENGINE_INVERTEDINDEX_H
#define SEARCH_ENGINE_INVERTEDINDEX_H

#include <cstddef>
#include <map>
#include <string>
#include <vector>

struct Entry
{
    std::size_t doc_id;
    std::size_t count;

    bool operator==(const Entry& other) const
    {
        return doc_id == other.doc_id && count == other.count;
    }
};

class InvertedIndex
{
public:
    void UpdateDocumentBase(std::vector<std::string> input_docs);
    std::vector<Entry> GetWordCount(const std::string& word) const;

private:
    std::map<std::string, std::vector<Entry>> freq_dictionary;
};

#endif

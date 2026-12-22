#include "ConverterJSON.h"
#include "SearchServer.h"

#include <exception>
#include <iostream>
#include <utility>

int main()
{
    try
    {
        ConverterJSON converter;
        std::cout << "Starting " << converter.GetName() << '\n';

        InvertedIndex index;
        index.UpdateDocumentBase(converter.GetTextDocuments());

        int limit = converter.GetResponsesLimit();
        SearchServer server(index, limit);
        auto results = server.search(converter.GetRequests());
        const auto& counts = server.GetResultCounts();

        Answers answers(results.size());

        for (std::size_t i = 0; i < results.size(); ++i)
        {
            std::cout << "Request " << i + 1 << ": " << counts[i] << '\n';

            for (std::size_t j = 0; j < results[i].size(); ++j)
            {
                const RelativeIndex& result = results[i][j];
                answers[i].emplace_back(static_cast<int>(result.doc_id), result.rank);
            }
        }

        converter.putAnswers(std::move(answers));
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }

    return 0;
}

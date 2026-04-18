#pragma once

#include "vectorlite/vector_store.hpp"
#include "vectorlite/vector_record.hpp"
#include <vector>
#include <unordered_map>
#include <string>

namespace vectorlite {

/**
 * @brief Search engine for performing exact cosine similarity search over a VectorStore.
 */
class SearchEngine {
public:
    /**
     * @brief Construct a new SearchEngine associated with a VectorStore.
     * @param store The VectorStore to search.
     */
    explicit SearchEngine(const VectorStore& store);

    /**
     * @brief Search for top-K closest vectors by cosine similarity.
     * @param query_embedding The query vector.
     * @param top_k The maximum number of results to return.
     * @return List of SearchResult sorted descending by similarity score.
     * @throws std::invalid_argument if dimensions mismatch.
     */
    std::vector<SearchResult> search(
        const std::vector<float>& query_embedding,
        int top_k) const;

    /**
     * @brief Search for top-K closest vectors by cosine similarity with metadata filters.
     * @param query_embedding The query vector.
     * @param top_k The maximum number of results to return.
     * @param filters Key-value metadata criteria that records must match exactly.
     * @return List of SearchResult sorted descending by similarity score.
     * @throws std::invalid_argument if dimensions mismatch.
     */
    std::vector<SearchResult> search(
        const std::vector<float>& query_embedding,
        int top_k,
        const std::unordered_map<std::string, std::string>& filters) const;

private:
    const VectorStore& m_store;
};

} // namespace vectorlite

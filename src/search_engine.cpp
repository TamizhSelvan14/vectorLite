#include "vectorlite/search_engine.hpp"
#include "vectorlite/similarity.hpp"
#include "vectorlite/metadata_filter.hpp"
#include <queue>
#include <algorithm>
#include <stdexcept>
#include <sstream>

namespace vectorlite {

// Comparison functor for min-heap
struct SearchResultMinCompare {
    bool operator()(const SearchResult& lhs, const SearchResult& rhs) const {
        return lhs.score > rhs.score; // Smallest score is on top
    }
};

SearchEngine::SearchEngine(const VectorStore& store) : m_store(store) {}

std::vector<SearchResult> SearchEngine::search(
    const std::vector<float>& query_embedding,
    int top_k) const {
    return search(query_embedding, top_k, {});
}

std::vector<SearchResult> SearchEngine::search(
    const std::vector<float>& query_embedding,
    int top_k,
    const std::unordered_map<std::string, std::string>& filters) const {

    if (top_k <= 0) {
        throw std::invalid_argument("Search top_k parameter must be greater than 0.");
    }

    if (query_embedding.empty()) {
        throw std::invalid_argument("Search query embedding cannot be empty.");
    }

    // Validate dimension against the store
    if (m_store.size() > 0 && query_embedding.size() != m_store.dimension()) {
        std::stringstream ss;
        ss << "Query dimension mismatch. Store expected: " << m_store.dimension()
           << ", Got: " << query_embedding.size();
        throw std::invalid_argument(ss.str());
    }

    // Min-heap to keep track of the top-K records with the highest score
    std::priority_queue<SearchResult, std::vector<SearchResult>, SearchResultMinCompare> min_heap;

    for (const auto& record : m_store.all()) {
        // Apply metadata filters
        if (!matches(record, filters)) {
            continue;
        }

        // Calculate cosine similarity
        double score = cosineSimilarity(query_embedding, record.embedding);

        SearchResult result;
        result.id = record.id;
        result.score = static_cast<float>(score);
        result.metadata = record.metadata;
        result.text = record.text;

        if (min_heap.size() < static_cast<size_t>(top_k)) {
            min_heap.push(result);
        } else if (result.score > min_heap.top().score) {
            min_heap.pop();
            min_heap.push(result);
        }
    }

    // Extract results from heap and sort descending
    std::vector<SearchResult> results;
    results.reserve(min_heap.size());
    while (!min_heap.empty()) {
        results.push_back(min_heap.top());
        min_heap.pop();
    }

    // Reverse to get descending order (highest score first)
    std::reverse(results.begin(), results.end());

    return results;
}

} // namespace vectorlite

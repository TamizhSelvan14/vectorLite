#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <optional>

namespace vectorlite {

/**
 * @brief Represents a single document embedding record with metadata and optional text snippet.
 */
struct VectorRecord {
    std::string id;
    std::vector<float> embedding;
    std::unordered_map<std::string, std::string> metadata;
    std::optional<std::string> text;
};

/**
 * @brief Represents a search query request containing the query vector, target top-K, and optional metadata filters.
 */
struct SearchRequest {
    std::vector<float> query_embedding;
    int top_k = 5;
    std::unordered_map<std::string, std::string> filters;
};

/**
 * @brief Represents a single search match result.
 */
struct SearchResult {
    std::string id;
    float score = 0.0f;
    std::unordered_map<std::string, std::string> metadata;
    std::optional<std::string> text;
};

} // namespace vectorlite

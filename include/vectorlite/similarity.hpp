#pragma once

#include <vector>

namespace vectorlite {

/**
 * @brief Computes the dot product of two float vectors.
 * @throws std::invalid_argument if dimensions do not match.
 */
double dotProduct(const std::vector<float>& a, const std::vector<float>& b);

/**
 * @brief Computes the L2 Euclidean norm (magnitude) of a vector.
 */
double norm(const std::vector<float>& a);

/**
 * @brief Computes the Cosine Similarity between two float vectors.
 *        cosine_similarity(A, B) = dot(A, B) / (norm(A) * norm(B))
 * @return Cosine similarity score in range [-1.0, 1.0], or 0.0 if either norm is zero.
 * @throws std::invalid_argument if dimensions do not match.
 */
double cosineSimilarity(const std::vector<float>& a, const std::vector<float>& b);

} // namespace vectorlite

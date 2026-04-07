#include "vectorlite/similarity.hpp"
#include <gtest/gtest.h>
#include <vector>

using namespace vectorlite;

// Test case for identical vectors (cosine similarity should be close to 1.0)
TEST(SimilarityTest, IdenticalVectors) {
    std::vector<float> a = {1.0f, 2.0f, 3.0f};
    std::vector<float> b = {1.0f, 2.0f, 3.0f};
    
    double similarity = cosineSimilarity(a, b);
    EXPECT_NEAR(similarity, 1.0, 1e-6);
}

// Test case for orthogonal vectors (cosine similarity should be close to 0.0)
TEST(SimilarityTest, OrthogonalVectors) {
    std::vector<float> a = {1.0f, 0.0f, 0.0f};
    std::vector<float> b = {0.0f, 1.0f, 0.0f};
    
    double similarity = cosineSimilarity(a, b);
    EXPECT_NEAR(similarity, 0.0, 1e-6);
}

// Test case for opposite vectors (cosine similarity should be close to -1.0)
TEST(SimilarityTest, OppositeVectors) {
    std::vector<float> a = {1.0f, -2.0f, 3.0f};
    std::vector<float> b = {-1.0f, 2.0f, -3.0f};
    
    double similarity = cosineSimilarity(a, b);
    EXPECT_NEAR(similarity, -1.0, 1e-6);
}

// Test case for dimension mismatch (should throw std::invalid_argument)
TEST(SimilarityTest, DimensionMismatch) {
    std::vector<float> a = {1.0f, 2.0f};
    std::vector<float> b = {1.0f, 2.0f, 3.0f};
    
    EXPECT_THROW(cosineSimilarity(a, b), std::invalid_argument);
    EXPECT_THROW(dotProduct(a, b), std::invalid_argument);
}

// Test case for zero vectors (should return 0.0 without crash/NaN)
TEST(SimilarityTest, ZeroVectors) {
    std::vector<float> zero = {0.0f, 0.0f, 0.0f};
    std::vector<float> normal = {1.0f, 2.0f, 3.0f};
    
    EXPECT_DOUBLE_EQ(cosineSimilarity(zero, normal), 0.0);
    EXPECT_DOUBLE_EQ(cosineSimilarity(normal, zero), 0.0);
    EXPECT_DOUBLE_EQ(cosineSimilarity(zero, zero), 0.0);
}

// Test case for dotProduct and norm functions
TEST(SimilarityTest, DotProductAndNorm) {
    std::vector<float> a = {3.0f, 4.0f};
    
    EXPECT_DOUBLE_EQ(norm(a), 5.0); // 3^2 + 4^2 = 25 -> sqrt(25) = 5
    
    std::vector<float> b = {2.0f, 5.0f};
    EXPECT_DOUBLE_EQ(dotProduct(a, b), 26.0); // 3*2 + 4*5 = 26
}

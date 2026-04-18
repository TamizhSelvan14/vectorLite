#include "vectorlite/search_engine.hpp"
#include "vectorlite/vector_store.hpp"
#include <gtest/gtest.h>

using namespace vectorlite;

// Helper to create a record quickly
VectorRecord createRecord(const std::string& id, const std::vector<float>& embedding, 
                          const std::unordered_map<std::string, std::string>& metadata, 
                          const std::string& text) {
    VectorRecord r;
    r.id = id;
    r.embedding = embedding;
    r.metadata = metadata;
    r.text = text;
    return r;
}

class SearchEngineTest : public ::testing::Test {
protected:
    VectorStore store;
    
    void SetUp() override {
        // Embeddings are of size 3. Let's make some simple, unit-normalized vectors.
        // doc1: along X-axis
        store.add(createRecord("doc1", {1.0f, 0.0f, 0.0f}, {{"type", "runbook"}, {"category", "db"}}, "database issues"));
        // doc2: along Y-axis
        store.add(createRecord("doc2", {0.0f, 1.0f, 0.0f}, {{"type", "postmortem"}, {"category", "db"}}, "database outage postmortem"));
        // doc3: along Z-axis
        store.add(createRecord("doc3", {0.0f, 0.0f, 1.0f}, {{"type", "runbook"}, {"category", "network"}}, "network lag troubleshooting"));
        // doc4: combinations
        store.add(createRecord("doc4", {0.707f, 0.707f, 0.0f}, {{"type", "runbook"}, {"category", "db"}}, "combined database checkout problem"));
    }
};

TEST_F(SearchEngineTest, ReturnsCorrectTop1) {
    SearchEngine engine(store);
    
    // Query very close to X-axis (doc1)
    std::vector<float> query = {0.99f, 0.01f, 0.0f};
    auto results = engine.search(query, 1);
    
    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].id, "doc1");
    EXPECT_GT(results[0].score, 0.95f);
}

TEST_F(SearchEngineTest, RespectsTopK) {
    SearchEngine engine(store);
    std::vector<float> query = {1.0f, 1.0f, 1.0f}; // arbitrary
    
    auto results = engine.search(query, 2);
    EXPECT_EQ(results.size(), 2);
    
    auto results_larger = engine.search(query, 10);
    EXPECT_EQ(results_larger.size(), 4); // only 4 records available
}

TEST_F(SearchEngineTest, RespectsMetadataFilters) {
    SearchEngine engine(store);
    std::vector<float> query = {1.0f, 0.0f, 0.0f};
    
    // Even though doc1 is perfect match, let's filter for "category=network"
    // Which only matches doc3 (cosine similarity will be 0.0, but it should be returned)
    std::unordered_map<std::string, std::string> filters = {{"category", "network"}};
    auto results = engine.search(query, 5, filters);
    
    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].id, "doc3");
}

TEST_F(SearchEngineTest, ReturnsResultsSortedDescending) {
    SearchEngine engine(store);
    std::vector<float> query = {0.9f, 0.1f, 0.0f}; // closest to doc1, then doc4, then doc2, then doc3
    
    auto results = engine.search(query, 4);
    ASSERT_EQ(results.size(), 4);
    
    EXPECT_EQ(results[0].id, "doc1");
    EXPECT_EQ(results[1].id, "doc4");
    EXPECT_EQ(results[2].id, "doc2");
    EXPECT_EQ(results[3].id, "doc3");
    
    // Check strict descending score order
    for (size_t i = 1; i < results.size(); ++i) {
        EXPECT_GE(results[i-1].score, results[i].score);
    }
}

TEST(SearchEngineEmptyTest, EmptyStoreReturnsEmptyResult) {
    VectorStore empty_store;
    SearchEngine engine(empty_store);
    
    std::vector<float> query = {1.0f, 2.0f};
    auto results = engine.search(query, 5);
    EXPECT_TRUE(results.empty());
}

TEST_F(SearchEngineTest, InvalidInputsThrow) {
    SearchEngine engine(store);
    std::vector<float> query = {1.0f, 0.0f, 0.0f};
    
    // Negative or zero top_k
    EXPECT_THROW(engine.search(query, 0), std::invalid_argument);
    EXPECT_THROW(engine.search(query, -5), std::invalid_argument);
    
    // Empty query vector
    std::vector<float> empty_query;
    EXPECT_THROW(engine.search(empty_query, 2), std::invalid_argument);
    
    // Dimension mismatch (store expected 3, got 2)
    std::vector<float> mismatch_query = {1.0f, 0.0f};
    EXPECT_THROW(engine.search(mismatch_query, 2), std::invalid_argument);
}

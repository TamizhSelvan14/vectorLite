#include "vectorlite/persistence.hpp"
#include "vectorlite/vector_store.hpp"
#include <gtest/gtest.h>
#include <fstream>
#include <cstdio>

using namespace vectorlite;

class PersistenceTest : public ::testing::Test {
protected:
    std::string temp_filename = "test_persistence_temp.json";

    void TearDown() override {
        // Clean up the temp file if it exists
        std::remove(temp_filename.c_str());
    }
};

TEST_F(PersistenceTest, SaveAndLoadCorrectness) {
    VectorStore store;
    
    VectorRecord r1;
    r1.id = "runbook_db";
    r1.embedding = {0.1f, -0.2f, 0.5f};
    r1.metadata = {{"type", "runbook"}, {"service", "db"}};
    r1.text = "How to restart database and fix lock contention.";

    VectorRecord r2;
    r2.id = "runbook_cache";
    r2.embedding = {0.8f, 0.0f, -0.1f};
    r2.metadata = {{"type", "runbook"}, {"service", "redis"}};
    r2.text = "Steps to flush redis cache safely.";
    
    store.add(r1);
    store.add(r2);

    // Save
    ASSERT_NO_THROW(saveJson(temp_filename, store));

    // Load
    VectorStore loaded_store = loadJson(temp_filename);

    EXPECT_EQ(loaded_store.size(), 2);
    EXPECT_EQ(loaded_store.dimension(), 3);

    auto loaded_r1 = loaded_store.get("runbook_db");
    ASSERT_TRUE(loaded_r1.has_value());
    EXPECT_EQ(loaded_r1->id, "runbook_db");
    EXPECT_EQ(loaded_r1->embedding, r1.embedding);
    EXPECT_EQ(loaded_r1->metadata, r1.metadata);
    ASSERT_TRUE(loaded_r1->text.has_value());
    EXPECT_EQ(loaded_r1->text.value(), r1.text.value());

    auto loaded_r2 = loaded_store.get("runbook_cache");
    ASSERT_TRUE(loaded_r2.has_value());
    EXPECT_EQ(loaded_r2->id, "runbook_cache");
    EXPECT_EQ(loaded_r2->embedding, r2.embedding);
    EXPECT_EQ(loaded_r2->metadata, r2.metadata);
    ASSERT_TRUE(loaded_r2->text.has_value());
    EXPECT_EQ(loaded_r2->text.value(), r2.text.value());
}

TEST_F(PersistenceTest, HandlesNullAndMissingText) {
    VectorStore store;
    VectorRecord r;
    r.id = "runbook_no_text";
    r.embedding = {0.5f, 0.5f};
    r.metadata = {{"type", "postmortem"}};
    // text is std::nullopt

    store.add(r);
    saveJson(temp_filename, store);

    VectorStore loaded = loadJson(temp_filename);
    ASSERT_EQ(loaded.size(), 1);
    auto loaded_r = loaded.get("runbook_no_text");
    ASSERT_TRUE(loaded_r.has_value());
    EXPECT_FALSE(loaded_r->text.has_value());
}

TEST_F(PersistenceTest, InvalidFileThrows) {
    EXPECT_THROW(loadJson("non_existent_file_xyz_123.json"), std::runtime_error);
    EXPECT_THROW(saveJson("/non_existent_directory_xyz/file.json", VectorStore()), std::runtime_error);
}

TEST_F(PersistenceTest, MalformedJsonThrows) {
    std::ofstream file(temp_filename);
    file << "{ \"dimension\": 3, \"records\": [ { \"id\": \"doc1\", \"embedding\": [1.0, 2.0] "; // unfinished json
    file.close();

    EXPECT_THROW(loadJson(temp_filename), std::invalid_argument);
}

TEST_F(PersistenceTest, DimensionMismatchThrows) {
    // Dimension says 3, but the records have size 2
    std::ofstream file(temp_filename);
    file << R"({
        "dimension": 3,
        "records": [
            {
                "id": "doc1",
                "embedding": [1.0, 0.0],
                "metadata": {"type": "test"},
                "text": "test document"
            }
        ]
    })";
    file.close();

    EXPECT_THROW(loadJson(temp_filename), std::invalid_argument);
}

TEST_F(PersistenceTest, MalformedMetadataThrows) {
    // Metadata value is not a string
    std::ofstream file(temp_filename);
    file << R"({
        "dimension": 2,
        "records": [
            {
                "id": "doc1",
                "embedding": [1.0, 0.0],
                "metadata": {"type": 123},
                "text": "test"
            }
        ]
    })";
    file.close();

    EXPECT_THROW(loadJson(temp_filename), std::invalid_argument);
}

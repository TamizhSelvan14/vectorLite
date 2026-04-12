#include "vectorlite/metadata_filter.hpp"
#include <gtest/gtest.h>

using namespace vectorlite;

TEST(MetadataFilterTest, ExactFilterMatch) {
    VectorRecord record;
    record.id = "doc1";
    record.embedding = {0.1f, 0.2f};
    record.metadata = {
        {"type", "runbook"},
        {"category", "database"},
        {"service", "checkout"}
    };

    std::unordered_map<std::string, std::string> filters = {
        {"type", "runbook"},
        {"category", "database"}
    };

    EXPECT_TRUE(matches(record, filters));
}

TEST(MetadataFilterTest, MissingKeyFails) {
    VectorRecord record;
    record.id = "doc1";
    record.embedding = {0.1f, 0.2f};
    record.metadata = {
        {"type", "runbook"}
    };

    std::unordered_map<std::string, std::string> filters = {
        {"type", "runbook"},
        {"service", "checkout"} // this key is missing
    };

    EXPECT_FALSE(matches(record, filters));
}

TEST(MetadataFilterTest, WrongValueFails) {
    VectorRecord record;
    record.id = "doc1";
    record.embedding = {0.1f, 0.2f};
    record.metadata = {
        {"type", "runbook"},
        {"service", "payment"}
    };

    std::unordered_map<std::string, std::string> filters = {
        {"type", "runbook"},
        {"service", "checkout"} // value is payment, not checkout
    };

    EXPECT_FALSE(matches(record, filters));
}

TEST(MetadataFilterTest, EmptyFilterMatchesAll) {
    VectorRecord record;
    record.id = "doc1";
    record.embedding = {0.1f, 0.2f};
    record.metadata = {
        {"type", "runbook"}
    };

    std::unordered_map<std::string, std::string> filters = {};

    EXPECT_TRUE(matches(record, filters));
}

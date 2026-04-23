#include "vectorlite/persistence.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <sstream>
#include <stdexcept>

using json = nlohmann::json;

namespace vectorlite {

void saveJson(const std::string& path, const VectorStore& store) {
    std::ofstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file for writing: " + path);
    }

    json j;
    j["dimension"] = store.dimension();

    json records_arr = json::array();
    for (const auto& record : store.all()) {
        json r_json;
        r_json["id"] = record.id;
        r_json["embedding"] = record.embedding;
        r_json["metadata"] = record.metadata;
        if (record.text.has_value()) {
            r_json["text"] = record.text.value();
        } else {
            r_json["text"] = nullptr;
        }
        records_arr.push_back(r_json);
    }

    j["records"] = records_arr;

    // Pretty print with 4 space indent
    file << j.dump(4);
}

VectorStore loadJson(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file for reading: " + path);
    }

    json j;
    try {
        file >> j;
    } catch (const json::parse_error& e) {
        throw std::invalid_argument("Malformed JSON syntax in file: " + std::string(e.what()));
    }

    if (!j.contains("dimension") || !j["dimension"].is_number_integer()) {
        throw std::invalid_argument("JSON is missing required integer field 'dimension'.");
    }
    if (!j.contains("records") || !j["records"].is_array()) {
        throw std::invalid_argument("JSON is missing required array field 'records'.");
    }

    size_t expected_dim = j["dimension"].get<size_t>();
    VectorStore store;
    
    // Explicitly set the store dimension. If the file specifies dimension but contains 
    // no records, the store should preserve that set dimension configuration.
    store.set_dimension(expected_dim);

    for (const auto& element : j["records"]) {
        if (!element.contains("id") || !element["id"].is_string()) {
            throw std::invalid_argument("Record is missing required string field 'id'.");
        }
        if (!element.contains("embedding") || !element["embedding"].is_array()) {
            throw std::invalid_argument("Record ID '" + element["id"].get<std::string>() + "' is missing array field 'embedding'.");
        }
        if (!element.contains("metadata") || !element["metadata"].is_object()) {
            throw std::invalid_argument("Record ID '" + element["id"].get<std::string>() + "' is missing object field 'metadata'.");
        }

        VectorRecord record;
        record.id = element["id"].get<std::string>();

        // Parse embedding
        for (const auto& val : element["embedding"]) {
            if (!val.is_number()) {
                throw std::invalid_argument("Embedding value in record ID '" + record.id + "' is not a number.");
            }
            record.embedding.push_back(val.get<float>());
        }

        // Validate dimension
        if (record.embedding.size() != expected_dim) {
            std::stringstream ss;
            ss << "Record ID '" << record.id << "' embedding size (" << record.embedding.size()
               << ") does not match store dimension (" << expected_dim << ").";
            throw std::invalid_argument(ss.str());
        }

        // Parse metadata
        for (auto it = element["metadata"].begin(); it != element["metadata"].end(); ++it) {
            if (!it.value().is_string()) {
                throw std::invalid_argument("Metadata values must be strings. Mismatched key: '" + it.key() + "' in record ID '" + record.id + "'.");
            }
            record.metadata[it.key()] = it.value().get<std::string>();
        }

        // Parse optional text
        if (element.contains("text") && !element["text"].is_null()) {
            if (!element["text"].is_string()) {
                throw std::invalid_argument("Record ID '" + record.id + "' field 'text' must be a string or null.");
            }
            record.text = element["text"].get<std::string>();
        }

        store.add(record);
    }

    return store;
}

} // namespace vectorlite

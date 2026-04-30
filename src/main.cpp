#include "vectorlite/vector_store.hpp"
#include "vectorlite/search_engine.hpp"
#include "vectorlite/persistence.hpp"
#include "vectorlite/benchmark.hpp"
#include <nlohmann/json.hpp>
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <fstream>

using json = nlohmann::json;

namespace {

void printUsage() {
    std::cerr << "Usage: vectorlite <command> [options]\n\n"
              << "Commands:\n"
              << "  search     Load a vector database and perform a query\n"
              << "             Options:\n"
              << "               --data <path>      Path to database JSON file (required)\n"
              << "               --query <path>     Path to query JSON file (required)\n"
              << "               --top-k <num>      Number of results to return (default: query file top_k, or 3)\n\n"
              << "  benchmark  Profile vector search execution speed\n"
              << "             Options:\n"
              << "               --records <num>    Number of records to generate (default: 10000)\n"
              << "               --dim <num>        Dimension size of vectors (default: 384)\n"
              << "               --queries <num>    Number of search queries to profile (default: 100)\n"
              << "               --top-k <num>      Top-k nearest neighbors to find (default: 5)\n\n"
              << "  add        Add a record to an existing database JSON file\n"
              << "             Options:\n"
              << "               --data <path>      Path to database JSON file (required)\n"
              << "               --id <string>      Unique ID of the new record (required)\n"
              << "               --embedding <str>  Comma-separated floats (required)\n"
              << "               --metadata <str>   Comma-separated key=value pairs (required)\n"
              << "               --text <string>    Optional description text\n";
}

std::unordered_map<std::string, std::string> parseMetadataString(const std::string& meta_str) {
    std::unordered_map<std::string, std::string> metadata;
    std::stringstream ss(meta_str);
    std::string item;
    while (std::getline(ss, item, ',')) {
        if (item.empty()) continue;
        size_t eq_pos = item.find('=');
        if (eq_pos == std::string::npos) {
            throw std::invalid_argument("Invalid metadata pair: '" + item + "'. Expected format: key=value");
        }
        std::string key = item.substr(0, eq_pos);
        std::string val = item.substr(eq_pos + 1);
        metadata[key] = val;
    }
    return metadata;
}

std::vector<float> parseEmbeddingString(const std::string& emb_str) {
    std::vector<float> embedding;
    std::stringstream ss(emb_str);
    std::string val;
    while (std::getline(ss, val, ',')) {
        if (val.empty()) continue;
        try {
            embedding.push_back(std::stof(val));
        } catch (const std::exception&) {
            throw std::invalid_argument("Invalid float value in embedding parameter: '" + val + "'");
        }
    }
    return embedding;
}

int handleSearch(int argc, char* argv[]) {
    std::string data_path;
    std::string query_path;
    int top_k = -1;

    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--data" && i + 1 < argc) {
            data_path = argv[++i];
        } else if (arg == "--query" && i + 1 < argc) {
            query_path = argv[++i];
        } else if (arg == "--top-k" && i + 1 < argc) {
            try {
                top_k = std::stoi(argv[++i]);
            } catch (const std::exception&) {
                std::cerr << "Error: --top-k must be a valid integer.\n";
                return 1;
            }
        }
    }

    if (data_path.empty() || query_path.empty()) {
        std::cerr << "Error: --data and --query are required for the search command.\n\n";
        printUsage();
        return 1;
    }

    try {
        // Load vector store
        vectorlite::VectorStore store = vectorlite::loadJson(data_path);

        // Load query
        std::ifstream q_file(query_path);
        if (!q_file.is_open()) {
            std::cerr << "Error: Failed to open query file: " << query_path << "\n";
            return 1;
        }

        json q_json;
        q_file >> q_json;

        if (!q_json.contains("embedding") || !q_json["embedding"].is_array()) {
            std::cerr << "Error: Query JSON file must contain an 'embedding' array.\n";
            return 1;
        }

        std::vector<float> query_emb;
        for (const auto& val : q_json["embedding"]) {
            if (!val.is_number()) {
                std::cerr << "Error: Query embedding values must be numeric.\n";
                return 1;
            }
            query_emb.push_back(val.get<float>());
        }

        std::unordered_map<std::string, std::string> filters;
        if (q_json.contains("filters") && q_json["filters"].is_object()) {
            for (auto it = q_json["filters"].begin(); it != q_json["filters"].end(); ++it) {
                if (!it.value().is_string()) {
                    std::cerr << "Error: Query metadata filter values must be strings. Filter key: " << it.key() << "\n";
                    return 1;
                }
                filters[it.key()] = it.value().get<std::string>();
            }
        }

        // CLI top-k overrides query JSON file config
        if (top_k <= 0) {
            if (q_json.contains("top_k") && q_json["top_k"].is_number_integer()) {
                top_k = q_json["top_k"].get<int>();
            } else if (q_json.contains("top-k") && q_json["top-k"].is_number_integer()) {
                top_k = q_json["top-k"].get<int>();
            } else {
                top_k = 3; // Default fallback
            }
        }

        vectorlite::SearchEngine engine(store);
        auto results = engine.search(query_emb, top_k, filters);

        // Render matching search results to stdout in JSON format
        json out_arr = json::array();
        for (const auto& res : results) {
            json item;
            item["id"] = res.id;
            item["score"] = res.score;
            item["metadata"] = res.metadata;
            if (res.text.has_value()) {
                item["text"] = res.text.value();
            } else {
                item["text"] = nullptr;
            }
            out_arr.push_back(item);
        }

        std::cout << out_arr.dump(4) << std::endl;
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

int handleBenchmark(int argc, char* argv[]) {
    vectorlite::BenchmarkConfig config;
    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--records" && i + 1 < argc) {
            config.num_records = std::stoull(argv[++i]);
        } else if (arg == "--dim" && i + 1 < argc) {
            config.dimension = std::stoull(argv[++i]);
        } else if (arg == "--queries" && i + 1 < argc) {
            config.num_queries = std::stoull(argv[++i]);
        } else if (arg == "--top-k" && i + 1 < argc) {
            config.top_k = std::stoi(argv[++i]);
        }
    }

    try {
        auto result = vectorlite::runBenchmark(config);
        vectorlite::printBenchmarkResult(result);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error running benchmark: " << e.what() << "\n";
        return 1;
    }
}

int handleAdd(int argc, char* argv[]) {
    std::string data_path;
    std::string id;
    std::string emb_str;
    std::string meta_str;
    std::string text;
    bool has_text = false;

    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--data" && i + 1 < argc) {
            data_path = argv[++i];
        } else if (arg == "--id" && i + 1 < argc) {
            id = argv[++i];
        } else if (arg == "--embedding" && i + 1 < argc) {
            emb_str = argv[++i];
        } else if (arg == "--metadata" && i + 1 < argc) {
            meta_str = argv[++i];
        } else if (arg == "--text" && i + 1 < argc) {
            text = argv[++i];
            has_text = true;
        }
    }

    if (data_path.empty() || id.empty() || emb_str.empty() || meta_str.empty()) {
        std::cerr << "Error: --data, --id, --embedding, and --metadata are required parameters for add.\n\n";
        printUsage();
        return 1;
    }

    try {
        // Load store
        vectorlite::VectorStore store = vectorlite::loadJson(data_path);

        // Build and add record
        vectorlite::VectorRecord record;
        record.id = id;
        record.embedding = parseEmbeddingString(emb_str);
        record.metadata = parseMetadataString(meta_str);
        if (has_text) {
            record.text = text;
        }

        store.add(record);

        // Persist store
        vectorlite::saveJson(data_path, store);

        std::cout << "Successfully added record '" << id << "' and persisted database to: " << data_path << "\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error adding record: " << e.what() << "\n";
        return 1;
    }
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage();
        return 1;
    }

    std::string command = argv[1];

    if (command == "search") {
        return handleSearch(argc, argv);
    } else if (command == "benchmark") {
        return handleBenchmark(argc, argv);
    } else if (command == "add") {
        return handleAdd(argc, argv);
    } else {
        std::cerr << "Error: Unknown command '" << command << "'\n\n";
        printUsage();
        return 1;
    }
}

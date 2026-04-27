#include "vectorlite/benchmark.hpp"
#include "vectorlite/vector_store.hpp"
#include "vectorlite/search_engine.hpp"
#include <random>
#include <chrono>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <stdexcept>

namespace vectorlite {

namespace {

std::vector<float> generateRandomVector(size_t dimension, std::mt19937& gen, std::uniform_real_distribution<float>& dis) {
    std::vector<float> vec(dimension);
    for (size_t i = 0; i < dimension; ++i) {
        vec[i] = dis(gen);
    }
    return vec;
}

void normalize(std::vector<float>& vec) {
    double s = 0.0;
    for (float f : vec) {
        s += static_cast<double>(f) * f;
    }
    double len = std::sqrt(s);
    if (len > 0.0) {
        for (float& f : vec) {
            f = static_cast<float>(static_cast<double>(f) / len);
        }
    }
}

} // namespace

BenchmarkResult runBenchmark(const BenchmarkConfig& config) {
    if (config.num_queries == 0) {
        throw std::invalid_argument("Benchmark query count must be greater than 0.");
    }
    if (config.dimension == 0) {
        throw std::invalid_argument("Benchmark dimension count must be greater than 0.");
    }
    if (config.top_k <= 0) {
        throw std::invalid_argument("Benchmark top_k parameter must be greater than 0.");
    }

    std::mt19937 gen(42); // deterministic seed for reproducibility
    std::uniform_real_distribution<float> dis(-1.0f, 1.0f);

    // Create and populate store
    VectorStore store;
    store.set_dimension(config.dimension);

    for (size_t i = 0; i < config.num_records; ++i) {
        VectorRecord record;
        record.id = "synthetic_" + std::to_string(i);
        record.embedding = generateRandomVector(config.dimension, gen, dis);
        if (config.normalize_vectors) {
            normalize(record.embedding);
        }
        record.metadata = {
            {"type", "synthetic"},
            {"category", (i % 2 == 0 ? "database" : "network")}
        };
        record.text = "Synthetic document record #" + std::to_string(i);
        store.add(record);
    }

    // Create query vectors
    std::vector<std::vector<float>> queries(config.num_queries);
    for (size_t i = 0; i < config.num_queries; ++i) {
        queries[i] = generateRandomVector(config.dimension, gen, dis);
        if (config.normalize_vectors) {
            normalize(queries[i]);
        }
    }

    SearchEngine engine(store);
    std::vector<double> latencies_ms;
    latencies_ms.reserve(config.num_queries);

    // Profile search queries
    for (size_t i = 0; i < config.num_queries; ++i) {
        auto start = std::chrono::high_resolution_clock::now();

        // Perform exact search without metadata filtering to profile raw O(N * D) complexity
        auto results = engine.search(queries[i], config.top_k);

        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> elapsed = end - start;
        latencies_ms.push_back(elapsed.count());
    }

    // Compute metrics
    double sum = 0.0;
    for (double latency : latencies_ms) {
        sum += latency;
    }
    double average = sum / config.num_queries;

    std::sort(latencies_ms.begin(), latencies_ms.end());

    // P50 (median)
    double p50 = latencies_ms[config.num_queries / 2];

    // P95
    size_t p95_idx = static_cast<size_t>(config.num_queries * 0.95);
    if (p95_idx >= config.num_queries) {
        p95_idx = config.num_queries - 1;
    }
    double p95 = latencies_ms[p95_idx];

    BenchmarkResult result;
    result.num_records = config.num_records;
    result.dimension = config.dimension;
    result.num_queries = config.num_queries;
    result.top_k = config.top_k;
    result.average_latency_ms = average;
    result.p50_latency_ms = p50;
    result.p95_latency_ms = p95;

    return result;
}

void printBenchmarkResult(const BenchmarkResult& result) {
    std::cout << "Dataset: " << result.num_records << " vectors\n";
    std::cout << "Dimension: " << result.dimension << "\n";
    std::cout << "Queries: " << result.num_queries << "\n";
    std::cout << "TopK: " << result.top_k << "\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Average latency: " << result.average_latency_ms << " ms\n";
    std::cout << "P50 latency: " << result.p50_latency_ms << " ms\n";
    std::cout << "P95 latency: " << result.p95_latency_ms << " ms\n";
}

} // namespace vectorlite

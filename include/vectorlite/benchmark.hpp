#pragma once

#include <cstddef>

namespace vectorlite {

/**
 * @brief Configuration parameters for the benchmark runner.
 */
struct BenchmarkConfig {
    size_t num_records = 10000;
    size_t dimension = 384;
    size_t num_queries = 100;
    int top_k = 5;
    bool normalize_vectors = true;
};

/**
 * @brief Results containing latency metrics and dataset parameters.
 */
struct BenchmarkResult {
    size_t num_records;
    size_t dimension;
    size_t num_queries;
    int top_k;
    double average_latency_ms;
    double p50_latency_ms;
    double p95_latency_ms;
};

/**
 * @brief Runs a latency profiling benchmark by generating random vectors,
 *        populating a VectorStore, executing queries, and profiling latency.
 * @param config The benchmark configuration parameters.
 * @return BenchmarkResult profiling statistics.
 */
BenchmarkResult runBenchmark(const BenchmarkConfig& config);

/**
 * @brief Formats and writes the benchmark results to standard output.
 * @param result The profiling results to display.
 */
void printBenchmarkResult(const BenchmarkResult& result);

} // namespace vectorlite

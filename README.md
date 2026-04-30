# VectorLite — C++ Vector Search Engine for RAG

**VectorLite** is a high-performance, lightweight C++ vector search engine designed specifically as the retrieval layer for RAG (Retrieval-Augmented Generation) systems. 

The primary use case is incident runbook retrieval for **RunbookOS**—an operations platform that ingests live incident reports (e.g., `"checkout-service database timeout and p95 latency spike"`) and retrieves the most relevant past postmortems, diagnostic steps, and runbooks.

---

## Features
* **Persistent Embedding Storage**: Save and reload vector databases to/from schema-validated JSON files.
* **Exact Cosine Similarity**: Mathematical computation of cosine similarity between query and candidate vectors.
* **Metadata Pre-Filtering**: Restrict search results to records matching specific categories (e.g., `service=checkout`, `severity=P1`) without paying the distance-computation cost of mismatched items.
* **Top-K Retrieval**: Efficient result aggregation using a priority-queue (min-heap) with $O(N \cdot D + N \log K)$ runtime complexity.
* **Latency Benchmarking**: Embedded latency profiling tools providing average, P50, and P95 latency stats.
* **Header/Source Separation**: Clean C++17 library interface with comprehensive unit tests.

---

## Repository Structure

```text
vectorlite/
  CMakeLists.txt       # Build configurations
  README.md            # Quickstart documentation
  architecture.md      # Ingestion & Retrieval flowcharts
  design.md            # Systems-level trade-offs & complexities
  benchmarks.md        # Performance profiling analysis
  include/
    vectorlite/
      vector_record.hpp    # Data models (VectorRecord, SearchResult)
      vector_store.hpp     # In-memory storage index
      similarity.hpp       # Similarity calculations
      search_engine.hpp    # Top-k retrieval logic
      metadata_filter.hpp  # Exact filtering mechanism
      persistence.hpp      # JSON loading/saving APIs
      benchmark.hpp        # Profiling harness
  src/
    vector_store.cpp
    similarity.cpp
    search_engine.cpp
    metadata_filter.cpp
    persistence.cpp
    benchmark.cpp
    main.cpp           # CLI entry point
  tests/
    test_similarity.cpp
    test_search_engine.cpp
    test_metadata_filter.cpp
    test_persistence.cpp
  data/
    runbooks_sample.json # Deterministic sample database (dim 8)
    query_samples.json   # Sample search query (dim 8)
  scripts/
    generate_sample_embeddings.py # Python helper to generate datasets
  docs/
    sample_search_output.json     # Saved CLI search result
    sample_benchmark_output.txt   # Saved CLI benchmark statistics
```

---

## Getting Started

### Prerequisites
* **C++17 Compiler** (GCC 9+, Clang 10+, or MSVC 2019+)
* **CMake 3.14+**
* **Make** or another build generator

---

### 1. Build Instructions

Build the C++ library, CLI binary, and unit tests using CMake:

```bash
# Create build directory
mkdir -p build && cd build

# Configure and compile
cmake -DCMAKE_BUILD_TYPE=Release ..
make
```

This compiles:
* `libvectorlite_lib.a` (Core retrieval library)
* `vectorlite` (CLI Binary)
* `vectorlite_tests` (Unit Test executable)

---

### 2. Run the Unit Tests

Execute the GoogleTest suite:

```bash
./build/vectorlite_tests
```

All 22 test cases cover similarity edge cases, metadata filters, persistence validation, and search sorting.

---

### 3. Run the CLI Search Demo

Run a search against our sample runbook database:

```bash
./build/vectorlite search \
  --data data/runbooks_sample.json \
  --query data/query_samples.json \
  --top-k 3
```

This command parses the database, matches documents that satisfy the metadata filters, and returns the top 3 results sorted by cosine similarity score:

```json
[
    {
        "id": "runbook_connection_pool",
        "metadata": {
            "category": "database",
            "service": "billing",
            "severity": "P2",
            "type": "runbook"
        },
        "score": 0.9975095987319946,
        "text": "Billing database pool expansion guidelines and connection leakage tracing using pg_stat_activity."
    },
    ...
]
```

---

### 4. Run Latency Benchmarks

Evaluate search throughput and tail latencies:

```bash
./build/vectorlite benchmark \
  --records 10000 \
  --dim 384 \
  --queries 100 \
  --top-k 5
```

Output:
```text
Dataset: 10000 vectors
Dimension: 384
Queries: 100
TopK: 5
Average latency: 11.72 ms
P50 latency: 11.62 ms
P95 latency: 13.21 ms
```

---

### 5. Manually Add Records to the Index

Inject a new runbook into your persistent storage file:

```bash
./build/vectorlite add \
  --data data/runbooks_sample.json \
  --id runbook_extra_db \
  --embedding "0.7,0.7,0.0,0.0,0.0,0.0,0.0,0.0" \
  --metadata "type=runbook,category=database,service=checkout" \
  --text "Steps to expansion checkout database pool sizes manually."
```

---

## RAG Integration & Architecture

VectorLite sits between your embedding models and prompt synthesis layers:

1. **Ingest**: Codebases and runbooks are split into paragraphs, vectorized, and written to VectorLite.
2. **Retrieve**: When an incident occurs in RunbookOS, its description is vectorized and queried against VectorLite.
3. **Augment**: Relevant text chunks returned by VectorLite are appended to the LLM system prompt context.
4. **Generate**: The LLM synthesizes targeted troubleshooting guides for SREs.

Detailed architectural charts are available in [architecture.md](architecture.md).

---

## Future Scaling Improvements
1. **SIMD Vectorization**: Accelerate dot products using AVX-512 vector instructions.
2. **ANN Indexing (HNSW/IVF)**: Transition to hierarchical navigable small-world graphs or centroid clustering when scaling beyond 1M+ vectors.
3. **Memory-Mapping (`mmap`)**: Query databases directly from disk memory without loading full vectors into RAM.
4. **Quantization**: Compress 32-bit floats into 8-bit integers (FP32 -> INT8) to lower memory usage.

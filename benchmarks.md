# Performance Benchmarks — VectorLite

This document presents the profiling results for **VectorLite** on exact search operations, analyzed under different configurations, and provides systems-level context for the observed latency metrics.

---

## 1. Benchmark Execution Results

Below is the latency profile gathered from running queries against a synthetic dataset of normalized vectors (dimension 384):

* **Dataset Size**: $10,000$ vectors
* **Dimension**: 384 (standard dimension for lightweight embeddings like `all-MiniLM-L6-v2`)
* **Total Queries Profiler**: 100
* **Neighbors Sought (Top-K)**: 5

### Latency Output metrics:
* **Average Latency**: **11.72 ms**
* **P50 (Median) Latency**: **11.62 ms**
* **P95 Latency**: **13.21 ms**

---

## 2. Systems Performance Analysis

### A. Linear Scaling ($O(N)$ Growth Curve)
Since VectorLite executes exact search (linear scanning), latency scales linearly with dataset size:
$$\text{Latency} \propto N \times D$$
* For $1,000$ vectors, search latency is roughly **~1.1 ms**.
* For $10,000$ vectors, search latency is **~11.7 ms**.
* For $100,000$ vectors, search latency is expected to scale to **~110–120 ms**.

For version 1 applications, this linear scalability is extremely predictable and matches the incident response timeline where sub-150ms retrieval is considered real-time.

### B. Latency Consistency (P50 vs. P95 Variance)
The difference between the median latency (P50: 11.62 ms) and the worst-case tail latency (P95: 13.21 ms) is minimal (~1.6 ms).
* **Predictable Traversal**: Unlike approximate graph indexes (like HNSW) which might encounter search path trapping or backtracking (resulting in high tail latency variance), exact search scans the exact same number of memory locations for every query.
* **OS Page Scheduling**: The minor variance observed is primarily caused by CPU cache evictions or thread context switching by the operating system scheduler rather than algorithmic variance.

### C. CPU and Memory Bandwidth Boundaries
Exact vector search is heavily **memory bandwidth bound** rather than CPU computation bound:
* Reading $10,000$ vectors of dimension 384 requires loading $10,000 \times 384 \times 4\text{ bytes} \approx 15.36\text{ MB}$ of vector data per query.
* Executing 100 queries means scanning $1.536\text{ GB}$ of data.
* Modern C++ loops compiled with optimizations (`-O3`) allow the compiler to generate SIMD operations that maximize CPU cache throughput. Keeping the dataset contiguous in memory prevents pointers chasing, maximizing the memory bus utilization.

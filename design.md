# Design Document — VectorLite

This document details the architectural decisions, design choices, trade-offs, complexity analysis, and the future roadmap for **VectorLite**.

---

## 1. Technical Choice Rationale

### Why C++?
AI infrastructure and vector databases demand maximum throughput, minimal latency, and deterministic resource utilization. C++ was chosen for VectorLite for several key systems reasons:
* **Zero-Cost Abstractions**: High-level representations (like classes, maps, and structures) compile down to optimized assembly code without garbage collection cycles, which could introduce unpredictable latency spikes during real-time retrieval in incident response.
* **Cache Friendliness**: Flat array storage (`std::vector<float>`) ensures embeddings are contiguous in memory, maximizing CPU cache line hits and enabling vector instructions (SIMD/AVX).
* **Deterministic Resource Control**: Precise memory allocation control is critical for high-dimensional vector datasets.

### Why Exact Search First?
For dataset sizes between $1\text{K}$ and $100\text{K}$ vectors (e.g., standard incident runbook corpuses for production infrastructure), exact search is highly feasible and preferred:
* **Guaranteed Correctness**: Approximate Nearest Neighbor (ANN) search algorithms (like HNSW or IVF) sacrifice recall for speed. For operational runbook retrieval, retrieving the wrong document (false negative) could delay incident remediation.
* **Low Initial Latency**: O(N * D) exact search executed in compiled C++ easily achieves sub-15ms latencies for $10,000$ vectors, which is well below the SLA bounds of incident retrieval systems.
* **No Index-Build Overhead**: Rebuilding complex graphs or clusters on insertion is slow. Exact search allows instant writes (adding records in $O(D)$ or $O(1)$) and makes records immediately searchable.

### Why Cosine Similarity?
Cosine similarity measures the cosine of the angle between two multi-dimensional vectors, projecting them onto a unit hypersphere:
$$\text{cosine\_similarity}(A, B) = \frac{A \cdot B}{\|A\| \|B\|}$$
* **Scale Invariance**: Runbook descriptions and incident logs vary in word length. Cosine similarity focuses on the *direction* (topic overlap) of the embeddings rather than magnitude, preventing document length bias from skewing similarity scores.
* **Unit Hypersphere Projection**: If embedding vectors are normalized to unit length ($\|A\| = 1$), cosine similarity simplifies directly to a simple dot product: $A \cdot B$. This halves the floating-point instructions required.

### Why Metadata Filtering Matters?
In a Retrieval-Augmented Generation (RAG) pipeline for infrastructure operations, raw vector similarity can pull irrelevant documents. For example, a "database memory leak" query might retrieve cache-related runbooks.
* **Scope Reduction**: Filtering by metadata (e.g., `service=checkout`, `severity=P1`) guarantees the retrieved context is relevant, preventing LLM hallucination and saving input token costs.
* **Pre-Filtering vs. Post-Filtering**: VectorLite implements exact pre-filtering. By skipping distance computations for non-matching records, metadata filtering actively reduces search latency to $O(M \cdot D)$ (where $M \le N$ is the number of matching records) rather than performing search and discarding mismatches.

---

## 2. Complexity Analysis

| Operation | Time Complexity (Exact Search) | Space Complexity | Notes |
| :--- | :--- | :--- | :--- |
| **Insert Record** | $O(D)$ | $O(D)$ | Vector dimension validation is $O(D)$. Map lookup is $O(1)$ on average. |
| **Delete Record** | $O(N)$ | $O(1)$ | Due to vector item deletion and index re-alignment. |
| **Lookup (Get)** | $O(1)$ | $O(1)$ | On average, using the hash map indexing. |
| **Similarity Search** | $O(N \cdot D + N \log K)$ | $O(K)$ | Exact distance computations + heap insertions. |

### Search Mathematical Complexity:
1. **Distance Computations**: We compare the $D$-dimensional query vector against $N$ records. Each cosine similarity computation takes $O(D)$ operations (dot product + norms). Total distance work is $O(N \cdot D)$.
2. **Top-K Selection**: Instead of sorting the entire list of $N$ results (which takes $O(N \log N)$), we maintain a min-heap (priority queue) of size $K$. Inserting each match into the heap takes $O(\log K)$ time. Total heap operations take $O(N \log K)$ time.
3. **Combined Complexity**: $O(N \cdot D + N \log K)$. Since $K \ll N$, the search speed is dominated by the linear scanning of vector spaces.

---

## 3. Persistence Format

To ensure portablity and readability for the portfolio version, VectorLite persists records in a single-file JSON format.

```json
{
  "dimension": 384,
  "records": [
    {
      "id": "runbook_db_timeout",
      "embedding": [0.12, -0.44, 0.87],
      "metadata": {
        "type": "runbook",
        "category": "database"
      },
      "text": "Steps to resolve database pool exhaustion..."
    }
  ]
}
```

### Schema Integrity Rules:
1. **Dimension Match**: On load, the parser validates that every vector in the `records` array exactly matches the top-level `dimension` integer. Mismatches throw an exception.
2. **Data Type Strictness**: Metadata values are verified to be strings. Embedding entries must be floats.
3. **Duplicate Prevention**: Rejects duplicate IDs in the file on startup, preventing corruption or inconsistent retrieval.

---

## 4. Advanced Future Roadmap (Million-Scale Vectors)

When scaling to millions of vectors, exact search becomes a bottleneck. Below are the architectural extensions designed for VectorLite's future iterations:

### A. HNSW (Hierarchical Navigable Small World) Indexing
HNSW converts the flat database into a multi-layered graph structure, transforming search complexity from $O(N)$ to $O(\log N)$.

```mermaid
graph TD
    subgraph HNSW Layered Graph
        L2[Layer 2 - Express Transit] -->|Coarse routing| L1[Layer 1 - Standard Navigation]
        L1 -->|Fine routing| L0[Layer 0 - All Vectors]
    end
```

* **Concept**: Inspired by skip-lists, top layers contain long-range connections for fast routing. The bottom layer (Layer 0) contains all vectors with short-range connections.
* **Retrieval Flow**: Start at the top layer, greedily traverse to the closest node, step down a layer, and repeat until target nearest neighbors are located on Layer 0.

### B. IVF (Inverted File Index) Clustering
IVF divides the vector space into $C$ distinct voronoi cells using K-Means clustering.

```mermaid
flowchart TD
    Query[Query Vector] --> Quantizer[Find nearest centroid among C clusters]
    Quantizer --> SearchCells[Scan only vectors in the matched clusters]
```

* **Concept**: Instead of searching $N$ vectors, we query the $C$ centroids. We identify the top $M$ closest centroids and scan only the vectors belonging to those clusters.
* **Complexity reduction**: Search complexity drops from $O(N \cdot D)$ to $O(C \cdot D + \frac{N}{C} \cdot D)$.

### C. Low-Level Hardware Optimization (SIMD & Memory-Mapping)
* **SIMD (AVX2 / AVX-512)**: Parallelize floating-point calculations during dot product accumulation, processing 8 or 16 floats in a single CPU instruction cycle.
* **Memory-Mapping (`mmap`)**: Instead of loading the entire JSON database into heap RAM, map binary files directly into virtual memory. This allows the OS kernel to cache vectors on-demand and supports database sizes larger than physical memory.
* **Quantization (Product Quantization / FP16)**: Compress 32-bit floats into 8-bit integers or 16-bit half-precision floats, reducing memory usage by 75% and speeding up bandwidth-bound distance scans.

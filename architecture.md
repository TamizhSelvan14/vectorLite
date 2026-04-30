# Architecture Document — VectorLite

This document outlines the system architecture of **VectorLite**, explaining the data ingestion pipeline and the query retrieval pipeline in RAG workflows.

---

## 1. System Ingestion Pipeline (Build / Write Path)

The ingestion pipeline converts unstructured operational documents (runbooks, logs, postmortems) into persistent, searchable embeddings.

```mermaid
flowchart LR
    Docs[Runbook Documents] --> Embedder[Embedding Model e.g. text-embedding-3-small]
    Embedder -->|Vector Array & Metadata| API[VectorLite CLI / Lib API]
    API -->|Validation & Memory Index| Store[VectorStore]
    Store -->|nlohmann/json Serialization| Disk[Persistent JSON Database]
```

### Components of the Ingestion Pipeline:
1. **Raw Document Source**: Operational files from RunbookOS (e.g., Markdown files detailing database failovers or cache cluster scaling steps).
2. **Embedding Model**: Unstructured text is passed to an embedding model (such as OpenAI's text-embedding-3-small or a local HuggingFace model like `all-MiniLM-L6-v2`) which outputs a deterministic high-dimensional vector (e.g., dimension 384 or 1536).
3. **Validation Layer**: The `VectorStore` verifies that the vector is not empty and matches the expected dimension of the existing corpus. It also ensures the unique document ID does not collide.
4. **JSON Serialization**: The records are serialized and saved to disk.

---

## 2. System Query Pipeline (Read / Search Path)

The query pipeline executes at runtime when an incident is triggered in RunbookOS, retrieving context to feed into an LLM.

```mermaid
flowchart TD
    Incident[Production Alert: DB timeout on checkout-service] --> QueryEmbed[Query Embedding Model]
    QueryEmbed -->|Query Vector + Filters| Engine[VectorLite SearchEngine]
    
    subgraph SearchEngine Execution
        Filter[1. Metadata Filter: Skip records without matching tags]
        Calc[2. Similarity Engine: Calculate cosine similarity score]
        Heap[3. Top-K Heap: Track best scores in min-heap]
        Sort[4. Return Results: Sort descending by score]
        Filter --> Calc
        Calc --> Heap
        Heap --> Sort
    end
    
    Disk[Persistent JSON DB] -->|Load on Startup| Engine
    Engine -->|Top-K Result Runbooks| RAG[RunbookOS RAG Context Builder]
    RAG -->|Enriched Prompt| LLM[LLM / ChatGPT]
    LLM -->|Remediation Guide| Ops[On-Call SRE Engineer]
```

### Retrieval Execution Flow:
1. **Incident Trigger**: RunbookOS receives an incident alert (e.g., `checkout-service database timeout and p95 latency spike`).
2. **Query Vectorization**: The alert summary is converted into a query embedding vector using the same embedding model used during ingestion.
3. **Exact Search and Filtering**:
   * **Pre-Filtering**: The `SearchEngine` scans records. If metadata filters (like `service=checkout`) are provided, it skips distance calculations for records that do not match the keys.
   * **Cosine Similarity**: The `Similarity` engine calculates the cosine distance between the query vector and matching record vectors.
   * **Min-Heap Update**: The engine maintains a min-heap of size $K$. If a score is higher than the heap's top (minimum score) element, the minimum is popped, and the new result is pushed. This maintains the top $K$ results in $O(N \log K)$ selection time.
4. **RAG Context Enrichment**: The text snippet and titles of the top $K$ matching runbooks are retrieved.
5. **LLM Synthesis**: The matched runbooks are injected into the prompt context for the LLM. The LLM synthesizes an action plan (e.g., "This looks like connection exhaustion. Based on Runbook X, check the pool parameters and scale the database replicas.").
6. **Remediation**: The action plan is presented to the on-call engineer for immediate resolution.

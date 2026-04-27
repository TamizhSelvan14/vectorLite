import os
import sys
from docx import Document
from docx.shared import Inches, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement, parse_xml
from docx.oxml.ns import nsdecls, qn

def create_document():
    doc = Document()

    # Define color scheme (Sleek Dark/Navy Theme)
    COLOR_PRIMARY = RGBColor(11, 37, 69)      # Deep Navy
    COLOR_SECONDARY = RGBColor(19, 75, 112)   # Steel Blue
    COLOR_DARK = RGBColor(40, 40, 40)         # Charcoal Dark
    COLOR_MUTED = RGBColor(120, 120, 120)     # Gray
    COLOR_BG_SHADE = "F4F6F9"                 # Light Cool Gray background for code blocks

    # Page Margins
    for section in doc.sections:
        section.top_margin = Inches(1.0)
        section.bottom_margin = Inches(1.0)
        section.left_margin = Inches(1.0)
        section.right_margin = Inches(1.0)

    # Configure Default Style
    style_normal = doc.styles['Normal']
    style_normal.font.name = 'Arial'
    style_normal.font.size = Pt(11)
    style_normal.font.color.rgb = COLOR_DARK

    # Document Header
    title_p = doc.add_paragraph()
    title_p.paragraph_format.space_before = Pt(0)
    title_p.paragraph_format.space_after = Pt(4)
    run_title = title_p.add_run("VectorLite")
    run_title.font.name = 'Arial'
    run_title.font.size = Pt(28)
    run_title.font.bold = True
    run_title.font.color.rgb = COLOR_PRIMARY

    subtitle_p = doc.add_paragraph()
    subtitle_p.paragraph_format.space_before = Pt(0)
    subtitle_p.paragraph_format.space_after = Pt(24)
    run_sub = subtitle_p.add_run("C++ Vector Search Engine for RAG — Resume & Developer Guide")
    run_sub.font.name = 'Arial'
    run_sub.font.size = Pt(14)
    run_sub.font.italic = True
    run_sub.font.color.rgb = COLOR_SECONDARY

    def add_heading_1(text):
        p = doc.add_paragraph()
        p.paragraph_format.keep_with_next = True
        p.paragraph_format.space_before = Pt(20)
        p.paragraph_format.space_after = Pt(6)
        run = p.add_run(text)
        run.font.name = 'Arial'
        run.font.size = Pt(18)
        run.font.bold = True
        run.font.color.rgb = COLOR_PRIMARY
        
        # Add bottom border style or horizontal separator
        return p

    def add_heading_2(text):
        p = doc.add_paragraph()
        p.paragraph_format.keep_with_next = True
        p.paragraph_format.space_before = Pt(14)
        p.paragraph_format.space_after = Pt(4)
        run = p.add_run(text)
        run.font.name = 'Arial'
        run.font.size = Pt(13)
        run.font.bold = True
        run.font.color.rgb = COLOR_SECONDARY
        return p

    def add_paragraph(text, space_after=6, bold=False):
        p = doc.add_paragraph()
        p.paragraph_format.space_after = Pt(space_after)
        p.paragraph_format.line_spacing = 1.15
        run = p.add_run(text)
        run.font.name = 'Arial'
        run.font.size = Pt(11)
        run.font.bold = bold
        return p

    def add_bullet(text, level=0):
        p = doc.add_paragraph(style='List Bullet')
        p.paragraph_format.space_after = Pt(4)
        p.paragraph_format.left_indent = Inches(0.25 * (level + 1))
        
        # Manually format the bullet runs
        parts = text.split("**")
        for i, part in enumerate(parts):
            run = p.add_run(part)
            run.font.name = 'Arial'
            run.font.size = Pt(11)
            if i % 2 == 1:
                run.font.bold = True
        return p

    def set_cell_background(cell, fill_hex):
        shading = parse_xml(f'<w:shd {nsdecls("w")} w:fill="{fill_hex}"/>')
        cell._tc.get_or_add_tcPr().append(shading)

    def add_code_block(code_lines):
        # We model a code block as a 1x1 table with shading and thin borders
        table = doc.add_table(rows=1, cols=1)
        table.autofit = False
        cell = table.cell(0, 0)
        cell.width = Inches(6.5)
        set_cell_background(cell, COLOR_BG_SHADE)
        
        # Add left border
        tcPr = cell._tc.get_or_add_tcPr()
        tcBorders = parse_xml(
            f'<w:tcBorders {nsdecls("w")}>\n'
            f'  <w:left w:val="single" w:sz="24" w:space="0" w:color="134B70"/>\n'
            f'  <w:top w:val="none"/>\n'
            f'  <w:bottom w:val="none"/>\n'
            f'  <w:right w:val="none"/>\n'
            f'</w:tcBorders>'
        )
        tcPr.append(tcBorders)

        p = cell.paragraphs[0]
        p.paragraph_format.space_before = Pt(4)
        p.paragraph_format.space_after = Pt(4)
        p.paragraph_format.left_indent = Inches(0.1)
        
        code_text = "\n".join(code_lines)
        run = p.add_run(code_text)
        run.font.name = 'Consolas'
        run.font.size = Pt(9.5)
        run.font.color.rgb = RGBColor(30, 30, 30)

        # Space out after the table
        spacer = doc.add_paragraph()
        spacer.paragraph_format.space_before = Pt(0)
        spacer.paragraph_format.space_after = Pt(6)

    def add_note_block(title, text):
        table = doc.add_table(rows=1, cols=1)
        table.autofit = False
        cell = table.cell(0, 0)
        cell.width = Inches(6.5)
        set_cell_background(cell, "F0F4F8") # Very soft blue background
        
        tcPr = cell._tc.get_or_add_tcPr()
        tcBorders = parse_xml(
            f'<w:tcBorders {nsdecls("w")}>\n'
            f'  <w:left w:val="single" w:sz="24" w:space="0" w:color="0B2545"/>\n'
            f'  <w:top w:val="none"/>\n'
            f'  <w:bottom w:val="none"/>\n'
            f'  <w:right w:val="none"/>\n'
            f'</w:tcBorders>'
        )
        tcPr.append(tcBorders)

        p = cell.paragraphs[0]
        p.paragraph_format.space_before = Pt(4)
        p.paragraph_format.space_after = Pt(2)
        p.paragraph_format.left_indent = Inches(0.1)
        
        run_title = p.add_run(f"★ {title}: ")
        run_title.font.name = 'Arial'
        run_title.font.bold = True
        run_title.font.size = Pt(10.5)
        run_title.font.color.rgb = COLOR_PRIMARY

        p2 = cell.add_paragraph()
        p2.paragraph_format.space_before = Pt(0)
        p2.paragraph_format.space_after = Pt(4)
        p2.paragraph_format.left_indent = Inches(0.1)
        
        run_text = p2.add_run(text)
        run_text.font.name = 'Arial'
        run_text.font.italic = True
        run_text.font.size = Pt(10)
        run_text.font.color.rgb = COLOR_DARK

        spacer = doc.add_paragraph()
        spacer.paragraph_format.space_before = Pt(0)
        spacer.paragraph_format.space_after = Pt(6)

    # 1. Project Overview & Pitch
    add_heading_1("1. Project Overview & Pitch")
    add_paragraph("VectorLite is a high-performance, lightweight, and predictable C++17 vector search engine designed specifically as the retrieval layer for RAG (Retrieval-Augmented Generation) systems.")
    add_bullet("**The Problem It Solves**: In high-stakes operations platforms (like incident response or automated runbook retrieval), queries are highly domain-specific, and false negatives (failing to retrieve the correct runbook due to approximate index errors) can cost thousands of dollars per minute of downtime.")
    add_bullet("**The VectorLite Solution**: VectorLite provides a deterministic, zero-dependency retrieval engine using exact cosine similarity, rigorous metadata pre-filtering (filtering out mismatched documents before computing distances), and min-heap-based Top-K selection. It includes a built-in JSON persistence format and latency benchmarking harness to profile tail latencies (P50/P95).")

    # 2. Key Architecture & Features
    add_heading_1("2. Key Architecture & Features")
    add_paragraph("VectorLite separates interface and implementation cleanly to ensure library modifiability, scalability, and testability. The primary modules include:")
    add_bullet("**VectorRecord & SearchResult** (vector_record.hpp): Plain C++ structures modeling raw datasets (unique identifier, float embedding vector, string metadata mapping, optional text).")
    add_bullet("**VectorStore** (vector_store.cpp): The in-memory storage registry that registers records, exposes lookups via standard hash indexing in O(1) time, and strictly enforces dimension consistency rules on inserts.")
    add_bullet("**Similarity Engine** (similarity.cpp): Computes inner dot-products, norm dimensions, and safe Cosine Similarity. Formulated to handle zero-vector edge cases safely without throwing arithmetic errors.")
    add_bullet("**MetadataFilter** (metadata_filter.cpp): Validates records against exact key-value filters.")
    add_bullet("**SearchEngine** (search_engine.cpp): Orchestrates pre-filtering, calculates distances, and utilizes a priority queue min-heap to keep the top-K records sorted in descending order.")
    add_bullet("**Persistence Layer** (persistence.cpp): Handles IO, saving and loading datasets to schema-validated JSON database files.")
    add_bullet("**Benchmark Profiler** (benchmark.cpp): Micro-benchmarking pipeline logging search speeds on large synthetic datasets with high-precision high-resolution clocks.")

    # 3. Mathematical & Algorithmic Analysis
    add_heading_1("3. Mathematical & Algorithmic Analysis")
    add_paragraph("If you are detailing this project on your resume, interviewers will likely drill down on complexity analysis and data structures. Here is the breakdown:")
    
    add_heading_2("Exact Cosine Similarity")
    add_paragraph("Cosine similarity evaluates the angular alignment between two multi-dimensional vectors:")
    add_paragraph("cosine_similarity(A, B) = (A · B) / (||A|| ||B||)", bold=True)
    add_bullet("**Scale Invariance**: Crucial for text embeddings because text length variance alters vector magnitude. Cosine similarity isolates the topic direction.")
    add_bullet("**Optimization Potential**: If vectors are normalized (||A|| = ||B|| = 1), similarity simplifies to a simple dot product: A · B, cutting math instructions by more than half.")

    add_heading_2("Bounded Min-Heap Selection")
    add_paragraph("Instead of sorting all N records (which takes O(N log N)), VectorLite maintains a min-heap (std::priority_queue with a custom comparison function) of size K:")
    add_bullet("**Insertion Logic**: Push elements until the heap size reaches K (O(K log K)). For every subsequent record, compare its similarity score to the minimum score in the heap (heap.top()). If the new score is greater, pop the minimum element and push the new one (O(log K)).")
    add_bullet("**Time Complexity**: O(N * D + N log K). Since K << N, this is significantly faster than sorting the database.")
    add_bullet("**Space Complexity**: O(K) extra space to store the top matches.")

    add_heading_2("Pre-Filtering vs. Post-Filtering")
    add_bullet("**Post-Filtering**: Compute cosine similarity for all N vectors, sort them, and then discard elements that don't match the metadata. (Wastes CPU cycles on discarded vectors; complexity remains O(N * D) distance calculations).")
    add_bullet("**VectorLite Pre-Filtering**: Evaluates the metadata first. If tags mismatch, it skips the distance calculation entirely. Reduces distance computations to O(M * D), where M <= N is the number of matching records.")

    # 4. How to Compile and Build the Project
    add_heading_1("4. How to Compile and Build the Project")
    add_paragraph("VectorLite uses CMake as its build generator. Follow these standard shell commands to compile the library, CLI, and test binary:")
    add_code_block([
        "# Navigate to the project root directory",
        "cd /Users/tamizh/Desktop/projects/VectorLite",
        "",
        "# Create and enter the build directory",
        "mkdir -p build && cd build",
        "",
        "# Configure CMake with Release optimizations (highly recommended for performance)",
        "cmake -DCMAKE_BUILD_TYPE=Release ..",
        "",
        "# Compile the target executables and library",
        "make"
    ])
    add_paragraph("This compiles three main artifacts in the build/ directory:")
    add_bullet("**lib/libvectorlite_lib.a** — The static library containing core search routines.")
    add_bullet("**vectorlite** — The Command-Line Interface (CLI) binary.")
    add_bullet("**vectorlite_tests** — The GoogleTest unit-testing executable.")

    # 5. How to Run and Verify the System
    add_heading_1("5. How to Run and Verify the System")
    
    add_heading_2("A. Run Unit Tests (GoogleTest)")
    add_paragraph("The codebase includes 22 rigorous unit tests covering similarity edge cases, search engine sort order, metadata pre-filtering, and persistence parsing logic.")
    add_code_block([
        "./build/vectorlite_tests"
    ])
    add_note_block("Pro-Tip", "Ensure all tests return [  PASSED  ] before committing any code changes or building final bundles.")

    add_heading_2("B. Run the CLI Search Engine")
    add_paragraph("Perform a query against the sample database of 8-dimensional incident runbooks:")
    add_code_block([
        "./build/vectorlite search \\",
        "  --data data/runbooks_sample.json \\",
        "  --query data/query_samples.json \\",
        "  --top-k 3"
    ])

    add_heading_2("C. Run the Performance Benchmark")
    add_paragraph("Profile the raw execution speed of the O(N * D) search loop under configurable loads:")
    add_code_block([
        "./build/vectorlite benchmark \\",
        "  --records 10000 \\",
        "  --dim 384 \\",
        "  --queries 100 \\",
        "  --top-k 5"
    ])

    add_heading_2("D. Add a Vector Record via CLI")
    add_paragraph("Manually add a new incident record directly into your persistent storage file:")
    add_code_block([
        "./build/vectorlite add \\",
        "  --data data/runbooks_sample.json \\",
        "  --id runbook_extra_db \\",
        "  --embedding \"0.7,0.7,0.0,0.0,0.0,0.0,0.0,0.0\" \\",
        "  --metadata \"type=runbook,category=database,service=checkout\" \\",
        "  --text \"Steps to expand checkout database pool sizes manually.\""
    ])

    # 6. How to Extend the Codebase (Developer Guide)
    add_heading_1("6. How to Extend the Codebase (Developer Guide)")
    add_paragraph("If an interviewer asks, 'How would you add a new distance metric (e.g., L2 Euclidean distance) to your search engine?', here are the concrete steps to implement it:")

    add_heading_2("Step 1: Add the Math Function to Similarity Header & Source")
    add_paragraph("1. Modify include/vectorlite/similarity.hpp:")
    add_code_block([
        "double euclideanDistance(const std::vector<float>& a, const std::vector<float>& b);"
    ])
    add_paragraph("2. Modify src/similarity.cpp:")
    add_code_block([
        "double euclideanDistance(const std::vector<float>& a, const std::vector<float>& b) {",
        "    if (a.size() != b.size()) {",
        "        throw std::invalid_argument(\"Vector dimension mismatch in euclideanDistance.\");",
        "    }",
        "    double sum = 0.0;",
        "    for (size_t i = 0; i < a.size(); ++i) {",
        "        double diff = static_cast<double>(a[i]) - static_cast<double>(b[i]);",
        "        sum += diff * diff;",
        "    }",
        "    return std::sqrt(sum);",
        "}"
    ])

    add_heading_2("Step 2: Add a Unit Test")
    add_paragraph("1. Modify tests/test_similarity.cpp:")
    add_code_block([
        "TEST(SimilarityTest, EuclideanDistanceCorrectness) {",
        "    std::vector<float> a = {1.0f, 2.0f};",
        "    std::vector<float> b = {4.0f, 6.0f};",
        "    // L2 Distance = sqrt((1-4)^2 + (2-6)^2) = sqrt(9 + 16) = 5.0",
        "    EXPECT_DOUBLE_EQ(euclideanDistance(a, b), 5.0);",
        "}"
    ])

    add_heading_2("Step 3: Integrate with SearchEngine")
    add_paragraph("1. Add a Metric Enum: Define a metric parameter inside SearchEngine::search to toggle between COSINE and L2_EUCLIDEAN.")
    add_paragraph("2. Adjust Min-Heap Comparison: For L2 distance, smaller distances indicate higher similarity. Thus, you would change your min-heap selection logic to behave as a max-heap (keeping the smallest distances on top) when evaluating L2.")

    # 7. Resume Talking Points & Interview Prep Q&A
    add_heading_1("7. Resume Talking Points & Interview Prep Q&A")
    
    add_heading_2("Q1: Why did you choose exact search over an approximate index like HNSW?")
    add_paragraph("Answer: HNSW (Hierarchical Navigable Small World) is excellent for millions of vectors but introduces graph-build overhead, index compilation latency, and compromises on search recall. For small-to-medium enterprise corpuses (e.g., standard incident runbook databases of 10,000 documents), exact linear search in C++ easily runs in sub-15ms. In an operational context like RunbookOS, retrieving a wrong runbook (false negative) has severe financial consequences. Thus, exact search provides 100% recall guarantees and supports instantaneous inserts with zero index reconstruction costs.")

    add_heading_2("Q2: How did you optimize the search loop performance?")
    add_paragraph("Answer: I achieved high performance through several design steps:")
    add_bullet("**Cache Locality**: Embedding vectors are stored contiguously in memory (std::vector<float>), avoiding heap fragmentations and maximizing CPU cache hits during linear scans.")
    add_bullet("**Pre-Filtering**: By applying metadata key-value filters before computing the cosine similarity, we prune the search space early and skip expensive floating-point arithmetic.")
    add_bullet("**Top-K Heap Selection**: Rather than sorting all search results (O(N log N)), we maintain a bounded min-heap of size K to select the top matches in O(N log K) time.")

    add_heading_2("Q3: How would you scale VectorLite to handle 10 million vectors?")
    add_paragraph("Answer: To scale beyond millions of vectors, I would implement three extensions:")
    add_bullet("**Hardware Acceleration (SIMD/AVX-512)**: Parallelize vector calculations so that the CPU can execute multiple floating-point dot products in a single instruction cycle.")
    add_bullet("**Product Quantization (PQ)**: Compress 32-bit floats into 8-bit integers (INT8), reducing RAM consumption by 75% and accelerating memory bus transfer times.")
    add_bullet("**IVF (Inverted File Index) / HNSW Clustering**: Group vectors into K-Means clusters (Voronoi cells). The search would then scan only the centroids, reducing distance calculations from O(N) to a fraction of the search space.")

    # Save Document
    doc_path = "/Users/tamizh/Desktop/projects/VectorLite/docs/VectorLite_Documentation.docx"
    doc.save(doc_path)
    print(f"Document successfully saved to {doc_path}")

if __name__ == '__main__':
    create_document()

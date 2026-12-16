# 2D Vector Scene Engine (`Primitive` & `VectorScene` ADTs)

![Language](https://img.shields.io/badge/Language-C17-00599C?style=flat-square&logo=c&logoColor=white)
![Tests](https://img.shields.io/badge/Unit%20Tests-166%2F166%20Passed-2ea44f?style=flat-square)
![Valgrind](https://img.shields.io/badge/Valgrind-0%20Leaks%20%7C%200%20Errors-2ea44f?style=flat-square)
![License](https://img.shields.io/badge/License-MIT-blue?style=flat-square)

A 2D vector graphics engine written in **C17** for the **Algorithms and Data Structures (AED)** course — **BSc in Computer and Informatics Engineering (LECI), Department of Electronics, Telecommunications and Informatics (DETI), University of Aveiro (2026/2027)**.

This project implements two encapsulated Abstract Data Types (**`Primitive`** and **`VectorScene`**) supporting heterogeneous 2D geometric shapes, lazy Axis-Aligned Bounding Boxes (*Lazy AABB*), depth-ordered rendering (*Painter's Algorithm*), two-phase spatial selection (*Two-Phase Picking*), linear RGB transparency (*Alpha Blending*), and binary PPM (P6) rasterization.

📄 **Full Technical Report (Portuguese):** [`docs/P9N_131898_132163.pdf`](docs/P9N_131898_132163.pdf)

---

## Authors

* **Henrique Gala** (Student #131898) — `Primitive` ADT, unit tests (Phases 1–3), spatial picking benchmarks, artistic composition, and technical report (Sections 1, 3, and 4).
* **Tomás Marques** (Student #132163) — `VectorScene` ADT, sorting algorithms, cross-review, depth-sorting analysis, and technical report (Sections 2 and 5).

---

## Repository Structure

```text
.
├── primitive.h / primitive_internal.h / primitive.c   # Primitive ADT (Tagged Union + Lazy AABB)
├── vector_scene.h / vector_scene.c                    # VectorScene ADT (Collection, Sort, Picking, Render, I/O)
├── unit_tests.c                                       # 166-case unit test suite (Phases 1–5)
├── demo_app.c                                         # Course-provided demonstration app
├── bench.c                                            # Experimental benchmarks (Sorting & Picking)
├── render_vsc.c                                       # Minimal CLI tool to render .vsc -> .ppm
├── scenes/
│   ├── art_group_131898_132163.vsc                    # Original artistic composition (39 primitives)
│   └── example_scene.vsc                              # Example scene file
├── assets/
│   └── art_group_131898_132163.png                    # Final rendered artistic composition
├── docs/
│   └── P9N_131898_132163.pdf                          # Final report (formal & experimental analysis)
├── Makefile
├── .clang-format
└── LICENSE
```

---

## Architecture & Design Highlights

### `Primitive` ADT
* **Strict Encapsulation:** Exposes an opaque handle in `primitive.h`, hiding internal struct layout inside `primitive_internal.h`.
* **Tagged Union:** `struct _Primitive` stores shared metadata (`id`, `type`, `color`, `alpha`, `z_index`, `aabb`, `is_aabb_dirty`) alongside a `union geom` discriminated at runtime by `PrimitiveType` (`PRIM_CIRCLE`, `PRIM_RECTANGLE`, `PRIM_SEGMENT`, `PRIM_POLYGON`).
* **Dynamic Polygon Vertex Array:** Secondary heap allocation is reserved exclusively for `PRIM_POLYGON` (`INITIAL_POLYGON_CAPACITY = 4`, $2\times$ geometric growth with safe temporary-pointer `realloc` to prevent leaks on allocation failure).
* **Lazy AABB Evaluation:** Geometric mutations invalidate the cached bounding box in $O(1)$ (`is_aabb_dirty = true`) and defer recomputation until queried via `primitive_get_aabb`. Line segments share `SEGMENT_TOLERANCE = 2.0` consistently across broad-phase and narrow-phase tests; empty polygons use an inverted AABB.

### `VectorScene` ADT
* **Memory Ownership:** Manages a dynamic pointer array `Primitive** primitives` (`INITIAL_SCENE_CAPACITY = 8`, $2\times$ growth), taking ownership of successfully added primitives and freeing them in cascade in `vector_scene_destroy` or `vector_scene_remove_primitive` (with contiguous left-shift).
* **`is_sorted` Invariant & `const`-Correctness:** Tracks whether primitives are sorted by ascending `z_index`. This enables early-exit top-down picking on sorted scenes and preserves the `const VectorScene*` contract in `vector_scene_render` by sorting a temporary pointer copy only when `!is_sorted`.
* **Instrumented Algorithms:**
  * **Depth Sorting (`SortStats`):** **Insertion Sort** ($\Theta(N)$ adaptive best case; $\Theta(N^2)$ average/worst case) vs. **Merge Sort** (stable $\Theta(N \log N)$ across all cases).
  * **Spatial Picking (`PickStats`):** Direct exact testing vs. two-phase filtering (**Broad-phase** AABB check $\rightarrow$ **Narrow-phase** exact geometry test).

---

## Build, Tests & Memory Verification

### 1. Build, Run Unit Tests & Check with Valgrind
```bash
# Compile unit_tests and demo_app (-Wall -Wextra -Wpedantic -std=c17 -g -O2)
make clean && make

# Run all 166 unit tests (Phases 1 to 5)
make test

# Verify zero memory leaks and zero access errors with Valgrind
make memcheck

# Run the demonstration application
make demo
```

### 2. Run Experimental Benchmarks (`bench.c`)
```bash
gcc -Wall -Wextra -Wpedantic -std=c17 -g -O2 bench.c primitive.c vector_scene.c -o bench -lm
./bench          # Run both Picking and Sorting benchmarks (outputs CSV files)
./bench picking  # Picking only (M = 1,000 clicks, N = 100..100,000, sparse vs. dense)
./bench sorting  # Sorting only (N = 100..100,000, sorted / reverse / random)
```

### 3. Render Standalone `.vsc` Scenes (`render_vsc.c`)
```bash
gcc -Wall -Wextra -Wpedantic -std=c17 -O2 render_vsc.c primitive.c vector_scene.c -o render_vsc -lm
./render_vsc scenes/art_group_131898_132163.vsc art_group_131898_132163.ppm
```

---

## Key Benchmark Results

*(Measured on Ubuntu 24.04 x86_64, AMD Ryzen 7 7730U, GCC 13.3.0 `-O2`, median of 5 runs)*

| Benchmark ($N = 100,000$) | Baseline Strategy | Optimized Strategy | Speedup / Ratio |
| :--- | :--- | :--- | :--- |
| **Sorting (Reverse — Worst Case)** | Insertion: `6.553 s` (`4.99995e9` comps) | Merge: `0.00345 s` (`815,024` comps) | **$1,901\times$ speedup** |
| **Sorting (Random — Average Case)** | Insertion: `3.185 s` (`2.509e9` comps) | Merge: `0.00843 s` (`1,536,405` comps) | **$378\times$ speedup** |
| **Sorting (Sorted — Best Case)** | Insertion: `0.000137 s` (`99,999` comps, `0` moves) | Merge: `0.00295 s` (`853,904` comps) | Insertion **$21\times$ faster** |
| **Picking (Sparse Scene, $M=1,000$)** | Direct: `97,762.78` exact/clk (`2.484 s`) | AABB: `0.07` exact/clk (`0.954 s`) | **$1.46 \times 10^6$ test ratio** ($2.60\times$ speedup) |
| **Picking (Dense Scene, $M=1,000$)** | Direct: `18,617.37` exact/clk (`0.470 s`) | AABB: `98.04` exact/clk (`0.169 s`) | **$189.90\times$ test ratio** ($2.78\times$ speedup) |

---

## Artistic Composition

<p align="center">
  <img src="assets/art_group_131898_132163.png" alt="Artistic Composition - Nocturnal Pikachu" width="480"/>
</p>

Original `600x500` vector scene defined in [`scenes/art_group_131898_132163.vsc`](scenes/art_group_131898_132163.vsc) using **39 primitives** (`17 CIRC`, `1 RECT`, `13 POLY` with 3 to 7 vertices, `8 SEG`), depth layers from `z = 1` to `z = 25`, and multi-layer *Alpha Blending* ($\alpha \in [0.20, 0.95]$).

---

## Academic Integrity & AI Transparency

In compliance with the University of Aveiro (DETI — AED) conditional AI usage policy, we transparently disclose the generative AI tools used as assistive development aids throughout this project:

* **Claude Sonnet 5.5 (Anthropic):** initial project planning and task division; conceptual clarification (*tagged unions*, `realloc`, Valgrind, Git); review of `primitive.c`, unit tests, and static review of `bench.c`; final grammar, coherence, and LaTeX formatting review of the report.
* **Google Gemini (`Flash 3.8`, `Pro Preview 3.1`, and `4 Hydrogen`):**
  * `primitive.c`: authored entirely by Henrique Gala; AI was used for conceptual guidance, code review, and robustness suggestions.
  * `vector_scene.c`: authored by Tomás Marques; audited with AI assistance for logical bugs, `const`-correctness, `is_sorted` handling, memory safety, and fixing the `POLY` vertex offset parser in `vector_scene_load_text`.
  * `unit_tests.c`: instructor-provided baseline + author-written Phase 1–3 tests + complementary Phase 4–5 edge-case tests drafted with AI assistance.
  * `bench.c`, `render_vsc.c`, plotting scripts, and initial coordinate layout of `scenes/art_group_131898_132163.vsc`: drafted with AI assistance and reviewed, adjusted, compiled, and executed by the authors.
  * Technical report: grammar, clarity, and LaTeX structuring assistance.
* **Validation & Ownership:** All delivered C code was compiled cleanly with `-Wall -Wextra -Wpedantic -std=c17`, verified against `166/166` unit tests and Valgrind (`0 leaks`, `0 errors`), and all experimental results come from real benchmark runs executed by the authors, who take full intellectual and technical responsibility for the project.

---

## License

Code authored by the project team is licensed under the **[MIT License](LICENSE)**. The base interface headers (`.h`), starter `Makefile`, `demo_app.c`, and `example_scene.vsc` were provided by the AED teaching staff at the University of Aveiro.

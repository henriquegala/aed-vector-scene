/**
 * @file bench.c
 * @brief Experimental Benchmarking Suite for Spatial Picking and Z-Index
 * Sorting
 *
 * Algoritmos e Estruturas de Dados 2026/2027
 * Departamento de Electrónica, Telecomunicações e Informática - UA
 *
 * @details
 *
 * 1. Two-Phase Spatial Picking Evaluation:
 *    Compares direct narrow-phase scanning (1-phase) against AABB-filtered
 *    picking (2-phase: broad-phase + narrow-phase) across both sparse scenes
 *    (scaled canvas, low overlap) and dense scenes (fixed 1000x1000 canvas,
 *    high AABB overlap).
 *
 * 2. Z-Index Sorting Complexity Analysis:
 *    Empirically contrasts O(N^2) Insertion Sort with O(N log N) MergeSort
 *    across sorted, reverse-sorted, and random z_index distributions,
 *    tracking both wall-clock execution time and exact comparison/swap counts.
 *
 * 3. Deterministic Reproducibility & Median Timing:
 *    Seeds the PRNG deterministically per configuration using `BENCH_SEED`
 *    offsets, validates functional equivalence outside timed loops, and
 *    computes the median over `TIMING_REPS` runs via Insertion Sort to mitigate
 *    OS scheduling jitter.
 */

/**
 * STUDENT NAME: Henrique Gala
 * STUDENT NUMBER: 131898
 * STUDENT NAME: Tomás Marques
 * STUDENT NUMBER: 132163
 */

#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "primitive.h"
#include "vector_scene.h"

/**
 * @details
 *
 * BENCH_PI (3.14159265358979323846):
 * High-precision Pi constant used for angular vertex placement when generating
 * concave star polygons without relying on non-standard M_PI extensions.
 */
#define BENCH_PI 3.14159265358979323846

/**
 * @details
 *
 * BENCH_SEED (42):
 * Base PRNG seed used to derive deterministic per-case seeds, ensuring
 * reproducible scene layouts, click sequences, and sorting inputs.
 */
#define BENCH_SEED 42

/**
 * @details
 *
 * NUM_CLICKS (1000):
 * Fixed number of random spatial picking queries executed per scene
 * configuration to amortize per-query overhead and obtain stable averages.
 */
#define NUM_CLICKS 1000

/**
 * @details
 *
 * TIMING_REPS (5):
 * Number of independent timing repetitions per benchmark case. Taking the
 * median filters out transient OS scheduling spikes.
 */
#define TIMING_REPS 5

// ============================================================================
// RANDOM NUMBER GENERATION (LINUX-TESTED)
// ============================================================================

/**
 * @brief Generates a pseudo-random double uniformly distributed within
 * [min_val, max_val].
 */
static double rand_double(double min_val, double max_val) {
  double t = (double)rand() / (double)RAND_MAX;
  return min_val + t * (max_val - min_val);
}

/**
 * @brief Generates a pseudo-random integer within the inclusive range
 * [min_val, max_val].
 */
static int rand_int(int min_val, int max_val) {
  return min_val + (rand() % (max_val - min_val + 1));
}

// ============================================================================
// INSERTION SORT FOR MEDIAN COMPUTATION
// ============================================================================

/**
 * @brief Sorts an array of timing samples in-place in ascending order using
 * O(N^2) Insertion Sort.
 */
static void insertion_sort_doubles(double a[], int n) {
  for (int i = 1; i < n; i++) {
    double key = a[i];
    int j = i - 1;
    while (j >= 0 && a[j] > key) {
      a[j + 1] = a[j];
      j--;
    }
    a[j + 1] = key;
  }
}

/**
 * @brief Computes the median of a timing sample array by sorting it in-place
 * and returning the middle element.
 */
static double median_of(double values[], int count) {
  insertion_sort_doubles(values, count);
  return values[count / 2];
}

// ============================================================================
// SCENE AND QUERY CLICK GENERATION
// ============================================================================

/**
 * @brief Creates an 8-vertex concave star polygon centered at (cx, cy) with
 * alternating outer and inner radii. Returns NULL on allocation failure.
 */
static Primitive *create_star_polygon(double cx, double cy, double r_outer,
                                      double r_inner, Color color,
                                      int z_index) {
  Primitive *poly = primitive_create_polygon(-1, color, 0.8, z_index);
  if (poly == NULL) {
    return NULL;
  }

  // Generate 8 vertices in ascending angular order to guarantee a simple
  // concave polygon without self-intersections.
  const int num_verts = 8;
  double angle_offset = rand_double(0.0, 2.0 * BENCH_PI);
  for (int v = 0; v < num_verts; v++) {
    double theta = angle_offset + ((double)v * 2.0 * BENCH_PI) / num_verts;
    double r = (v % 2 == 0) ? r_outer : r_inner;
    Point pt = {cx + r * cos(theta), cy + r * sin(theta)};
    if (!polygon_add_vertex(poly, pt)) {
      primitive_destroy(poly);
      return NULL;
    }
  }
  return poly;
}

/**
 * @brief Generates a randomized scene with n primitives in either sparse or
 * dense spatial configuration, sorting it by ascending z_index before
 * returning. Releases partial allocations and returns NULL on failure.
 */
static VectorScene *generate_scene(int n, bool dense, int *out_w, int *out_h) {
  int width = dense ? 1000 : (int)(100.0 * sqrt((double)n));
  int height = width;
  *out_w = width;
  *out_h = height;

  Color bg = {255, 255, 255};
  VectorScene *scene = vector_scene_create(width, height, bg);
  if (scene == NULL) {
    return NULL;
  }

  for (int i = 0; i < n; i++) {
    Color col = {(uint8_t)rand_int(0, 255), (uint8_t)rand_int(0, 255),
                 (uint8_t)rand_int(0, 255)};
    int z = rand_int(0, n);
    int kind = i % 4;
    Primitive *p = NULL;

    if (!dense) {
      // Sparse scene: small shapes distributed across a sqrt(N)-scaled canvas.
      double cx = rand_double(20.0, (double)width - 20.0);
      double cy = rand_double(20.0, (double)height - 20.0);

      if (kind == 0) {
        p = primitive_create_circle(-1, (Point){cx, cy}, rand_double(8.0, 20.0),
                                    col, 1.0, z);
      } else if (kind == 1) {
        p = primitive_create_rectangle(-1, (Point){cx, cy},
                                       rand_double(10.0, 35.0),
                                       rand_double(10.0, 35.0), col, 1.0, z);
      } else if (kind == 2) {
        double dx = rand_double(-25.0, 25.0);
        double dy = rand_double(-25.0, 25.0);
        p = primitive_create_segment(-1, (Point){cx, cy},
                                     (Point){cx + dx, cy + dy}, col, 1.0, z);
      } else {
        double r_out = rand_double(12.0, 25.0);
        p = create_star_polygon(cx, cy, r_out, r_out * 0.45, col, z);
      }
    } else {
      // Dense scene: fixed 1000x1000 canvas with heavy AABB overlap.
      if (kind == 0) {
        double cx = rand_double(250.0, 750.0);
        double cy = rand_double(250.0, 750.0);
        p = primitive_create_circle(-1, (Point){cx, cy},
                                    rand_double(15.0, 45.0), col, 1.0, z);
      } else if (kind == 1) {
        double x = rand_double(100.0, 600.0);
        double y = rand_double(100.0, 800.0);
        p = primitive_create_rectangle(-1, (Point){x, y},
                                       rand_double(250.0, 450.0),
                                       rand_double(6.0, 15.0), col, 1.0, z);
      } else if (kind == 2) {
        Point p1 = {rand_double(50.0, 350.0), rand_double(50.0, 350.0)};
        Point p2 = {rand_double(650.0, 950.0), rand_double(650.0, 950.0)};
        p = primitive_create_segment(-1, p1, p2, col, 1.0, z);
      } else {
        double cx = rand_double(350.0, 650.0);
        double cy = rand_double(350.0, 650.0);
        double r_out = rand_double(200.0, 340.0);
        p = create_star_polygon(cx, cy, r_out, r_out * 0.15, col, z);
      }
    }

    if (p == NULL || vector_scene_add_primitive(scene, p) < 0) {
      primitive_destroy(p);
      vector_scene_destroy(scene);
      return NULL;
    }
  }

  // Sort primitives by ascending z_index before running picking queries.
  SortStats sort_stats = {0, 0};
  vector_scene_sort_by_z(scene, true, &sort_stats);
  return scene;
}

/**
 * @brief Dynamically allocates and populates an array of m random query
 * points within the [0, width] x [0, height] bounds. Returns NULL on failure.
 */
static Point *generate_clicks(int m, int width, int height) {
  Point *clicks = malloc((size_t)m * sizeof(Point));
  if (clicks == NULL) {
    return NULL;
  }
  for (int i = 0; i < m; i++) {
    clicks[i].x = rand_double(0.0, (double)width);
    clicks[i].y = rand_double(0.0, (double)height);
  }
  return clicks;
}

// ============================================================================
// PICKING BENCHMARK EXECUTION
// ============================================================================

/**
 * @brief Executes the picking benchmark for a single (n, m, dense)
 * configuration. Validates exact equivalence between direct and AABB-optimized
 * modes before separately timing TIMING_REPS runs of each strategy and
 * writing summary metrics to stdout and optional CSV output.
 */
static void benchmark_case(int n, int m, bool dense, FILE *csv) {
  srand((unsigned int)(BENCH_SEED + n + (dense ? 1000000 : 0)));

  int width = 0, height = 0;
  VectorScene *scene = generate_scene(n, dense, &width, &height);
  Point *clicks = generate_clicks(m, width, height);
  if (scene == NULL || clicks == NULL) {
    printf("Erro de alocacao de memoria para N = %d\n", n);
    free(clicks);
    vector_scene_destroy(scene);
    return;
  }

  // 1. Validate functional equivalence and collect PickStats outside timing
  // loops to prevent assertion and branching overhead from skewing results.
  unsigned long total_exact_dir = 0;
  unsigned long total_aabb_opt = 0;
  unsigned long total_exact_opt = 0;
  int hits = 0;

  for (int i = 0; i < m; i++) {
    PickStats s_dir = {0, 0};
    PickStats s_opt = {0, 0};

    Primitive *p_dir =
        vector_scene_pick_top_primitive(scene, clicks[i], false, &s_dir);
    Primitive *p_opt =
        vector_scene_pick_top_primitive(scene, clicks[i], true, &s_opt);

    assert(p_dir == p_opt);
    if (p_dir != NULL) {
      hits++;
    }

    total_exact_dir += s_dir.exact_tests;
    total_aabb_opt += s_opt.aabb_tests;
    total_exact_opt += s_opt.exact_tests;
  }

  // 2. Measure 1-phase Direct Mode independently across TIMING_REPS runs.
  double times_dir[TIMING_REPS];
  for (int r = 0; r < TIMING_REPS; r++) {
    PickStats dummy = {0, 0};
    int hits_run = 0;

    clock_t t0 = clock();
    for (int i = 0; i < m; i++) {
      Primitive *p =
          vector_scene_pick_top_primitive(scene, clicks[i], false, &dummy);
      if (p != NULL) {
        hits_run++;
      }
    }
    clock_t t1 = clock();

    assert(hits_run == hits);
    times_dir[r] = (double)(t1 - t0) / (double)CLOCKS_PER_SEC;
  }

  // 3. Measure 2-phase AABB-Optimized Mode independently across TIMING_REPS
  // runs.
  double times_opt[TIMING_REPS];
  for (int r = 0; r < TIMING_REPS; r++) {
    PickStats dummy = {0, 0};
    int hits_run = 0;

    clock_t t0 = clock();
    for (int i = 0; i < m; i++) {
      Primitive *p =
          vector_scene_pick_top_primitive(scene, clicks[i], true, &dummy);
      if (p != NULL) {
        hits_run++;
      }
    }
    clock_t t1 = clock();

    assert(hits_run == hits);
    times_opt[r] = (double)(t1 - t0) / (double)CLOCKS_PER_SEC;
  }

  double med_dir = median_of(times_dir, TIMING_REPS);
  double med_opt = median_of(times_opt, TIMING_REPS);
  double hit_rate = (100.0 * (double)hits) / (double)m;
  double exact_ratio = (total_exact_opt > 0)
                           ? ((double)total_exact_dir / (double)total_exact_opt)
                           : 0.0;
  double speedup = (med_opt > 0.0) ? (med_dir / med_opt) : 0.0;

  const char *label = dense ? "densa" : "esparsa";
  printf("%-7d | %-7s | AABB/clk: %9.2f | ExDir: %9.2f | ExOpt: %9.2f | "
         "RacioEx: %7.2f | Hits: %5.1f%% | Tdir: %.5fs | Topt: %.5fs | "
         "Speedup: %.2fx\n",
         n, label, (double)total_aabb_opt / m, (double)total_exact_dir / m,
         (double)total_exact_opt / m, exact_ratio, hit_rate, med_dir, med_opt,
         speedup);

  if (csv != NULL) {
    fprintf(csv, "%d,%d,%s,%.2f,%.2f,%.2f,%.2f,%.2f,%.6f,%.6f,%.2f\n", n, m,
            label, (double)total_aabb_opt / m, (double)total_exact_dir / m,
            (double)total_exact_opt / m, exact_ratio, hit_rate, med_dir,
            med_opt, speedup);
  }

  free(clicks);
  vector_scene_destroy(scene);
}

// ============================================================================
// Z-INDEX SORTING BENCHMARK (INSERTION SORT VS. MERGE SORT)
// ============================================================================

typedef enum {
  DIST_SORTED = 0,
  DIST_REVERSE = 1,
  DIST_RANDOM = 2
} ZDistribution;

/**
 * @brief Maps a ZDistribution enum value to its human-readable label for
 * console and CSV reporting.
 */
static const char *dist_name(ZDistribution dist) {
  switch (dist) {
  case DIST_SORTED:
    return "ordenada";
  case DIST_REVERSE:
    return "inversa";
  case DIST_RANDOM:
    return "aleatoria";
  }
  return "desconhecida";
}

/**
 * @brief Creates a scene populated with n uniform circles whose z_index values
 * follow the specified input distribution. Returns NULL on allocation failure.
 */
static VectorScene *generate_sort_scene(int n, ZDistribution dist) {
  Color bg = {255, 255, 255};
  Color col = {0, 120, 200};
  VectorScene *scene = vector_scene_create(1000, 1000, bg);
  if (scene == NULL) {
    return NULL;
  }

  for (int i = 0; i < n; i++) {
    int z = 0;
    if (dist == DIST_SORTED) {
      z = i;
    } else if (dist == DIST_REVERSE) {
      z = n - 1 - i;
    } else {
      z = rand();
    }

    Primitive *p =
        primitive_create_circle(-1, (Point){100.0, 100.0}, 10.0, col, 1.0, z);
    if (p == NULL || vector_scene_add_primitive(scene, p) < 0) {
      primitive_destroy(p);
      vector_scene_destroy(scene);
      return NULL;
    }
  }
  return scene;
}

/**
 * @brief Asserts that all primitives in the scene are ordered by
 * non-decreasing z_index.
 */
static void verify_sorted(const VectorScene *scene) {
  size_t count = vector_scene_get_count(scene);
  for (size_t i = 1; i < count; i++) {
    int prev_z = primitive_get_z_index(
        vector_scene_get_primitive_by_index(scene, i - 1));
    int curr_z =
        primitive_get_z_index(vector_scene_get_primitive_by_index(scene, i));
    assert(prev_z <= curr_z);
  }
}

/**
 * @brief Benchmarks a sorting algorithm (Insertion Sort or MergeSort) over
 * TIMING_REPS fresh scene instances with identical PRNG seeding. Verifies
 * post-sort ordering on the first run and consistent operation counts across
 * repetitions, outputting the median runtime and collected SortStats.
 */
static void run_sort_algorithm(int n, ZDistribution dist, bool use_fast,
                               double *out_median_s, SortStats *out_stats) {
  double times[TIMING_REPS];
  SortStats ref_stats = {0, 0};

  for (int r = 0; r < TIMING_REPS; r++) {
    // Re-seed identically each repetition so every timed run sorts the exact
    // same initial z_index sequence.
    srand((unsigned int)(BENCH_SEED + n + (int)dist * 1000000));
    VectorScene *scene = generate_sort_scene(n, dist);
    if (scene == NULL) {
      printf("Erro de alocacao na ordenacao para N = %d\n", n);
      *out_median_s = 0.0;
      out_stats->comparisons = 0;
      out_stats->swaps = 0;
      return;
    }

    SortStats st = {0, 0};
    clock_t t0 = clock();
    vector_scene_sort_by_z(scene, use_fast, &st);
    clock_t t1 = clock();

    if (r == 0) {
      verify_sorted(scene);
      ref_stats = st;
    } else {
      assert(st.comparisons == ref_stats.comparisons);
      assert(st.swaps == ref_stats.swaps);
    }

    times[r] = (double)(t1 - t0) / (double)CLOCKS_PER_SEC;
    vector_scene_destroy(scene);
  }

  *out_median_s = median_of(times, TIMING_REPS);
  *out_stats = ref_stats;
}

/**
 * @brief Runs both Insertion Sort and MergeSort on a given (n, dist) pair,
 * computing the resulting speedup and printing metrics to stdout and CSV.
 */
static void benchmark_sort_case(int n, ZDistribution dist, FILE *csv) {
  double t_ins = 0.0;
  double t_mrg = 0.0;
  SortStats s_ins = {0, 0};
  SortStats s_mrg = {0, 0};

  run_sort_algorithm(n, dist, false, &t_ins, &s_ins);
  run_sort_algorithm(n, dist, true, &t_mrg, &s_mrg);

  double speedup = (t_mrg > 0.0) ? (t_ins / t_mrg) : 0.0;
  const char *label = dist_name(dist);

  printf("%-7d | %-9s | InsCmp: %11lu | InsSwp: %11lu | Tins: %.5fs | "
         "MrgCmp: %8lu | MrgSwp: %9lu | Tmrg: %.5fs | Speedup: %.2fx\n",
         n, label, s_ins.comparisons, s_ins.swaps, t_ins, s_mrg.comparisons,
         s_mrg.swaps, t_mrg, speedup);

  if (csv != NULL) {
    fprintf(csv, "%d,%s,%lu,%lu,%.6f,%lu,%lu,%.6f,%.2f\n", n, label,
            s_ins.comparisons, s_ins.swaps, t_ins, s_mrg.comparisons,
            s_mrg.swaps, t_mrg, speedup);
  }
}

// ============================================================================
// ENTRY POINT
// ============================================================================

/**
 * @brief Runs the picking and/or sorting benchmark suites according to optional
 * CLI mode selection ("picking" or "sorting") and exports results to CSV.
 */
int main(int argc, char **argv) {
  const int ns[] = {100, 500, 1000, 5000, 10000, 50000, 100000};
  const int num_ns = (int)(sizeof(ns) / sizeof(ns[0]));

  bool run_pick = (argc < 2 || strcmp(argv[1], "picking") == 0);
  bool run_sort = (argc < 2 || strcmp(argv[1], "sorting") == 0);

  if (run_pick) {
    FILE *csv_pick = fopen("picking_results.csv", "w");
    if (csv_pick != NULL) {
      fprintf(csv_pick,
              "N,M,densidade,aabb_tests_clique,exact_dir_clique,"
              "exact_opt_clique,racio_exact,taxa_acertos_pct,tempo_dir_s,"
              "tempo_opt_s,speedup\n");
    }

    printf("=== Benchmark Picking (M = %d cliques, Mediana de %d execucoes) "
           "===\n\n",
           NUM_CLICKS, TIMING_REPS);

    for (int d = 0; d < 2; d++) {
      bool dense = (d == 1);
      for (int i = 0; i < num_ns; i++) {
        benchmark_case(ns[i], NUM_CLICKS, dense, csv_pick);
      }
      printf("\n");
    }

    if (csv_pick != NULL) {
      fclose(csv_pick);
      printf("Resultados guardados em 'picking_results.csv'.\n\n");
    }
  }

  if (run_sort) {
    FILE *csv_sort = fopen("sorting_results.csv", "w");
    if (csv_sort != NULL) {
      fprintf(csv_sort, "N,distribuicao,ins_comparisons,ins_swaps,tempo_ins_s,"
                        "mrg_comparisons,mrg_swaps,tempo_mrg_s,speedup\n");
    }

    printf("=== Benchmark Ordenacao (Mediana de %d execucoes) ===\n\n",
           TIMING_REPS);

    for (int d = 0; d < 3; d++) {
      for (int i = 0; i < num_ns; i++) {
        benchmark_sort_case(ns[i], (ZDistribution)d, csv_sort);
      }
      printf("\n");
    }

    if (csv_sort != NULL) {
      fclose(csv_sort);
      printf("Resultados guardados em 'sorting_results.csv'.\n");
    }
  }

  return EXIT_SUCCESS;
}
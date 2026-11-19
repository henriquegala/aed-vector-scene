/**
 * @file vector_scene.c
 * @brief Implementation of the VectorScene ADT (2D Vector Scene)
 *
 * Algoritmos e Estruturas de Dados 2026/2027
 * Departamento de Electrónica, Telecomunicações e Informática - UA
 *
 * @details
 *
 * 1. Opaque ADT & Dynamic Pointer Array:
 *    The concrete `struct _VectorScene` layout is hidden from `vector_scene.h`
 *    to enforce encapsulation. Scene primitives are stored in a contiguous,
 *    dynamically resized array of `Primitive *` pointers that doubles in
 *    capacity on overflow.
 *
 * 2. Lazy Z-Order Tracking (`is_sorted`):
 *    Maintains an `is_sorted` invariant indicating whether primitives are
 *    ordered by ascending `z_index`. Out-of-order insertions or `z_index`
 *    mutations invalidate the flag, allowing sorted picking to exit early
 *    while preserving correct tie-breaking on unsorted scenes.
 *
 * 3. Two-Phase Picking & Alpha-Blended Rasterization:
 *    Spatial picking scans top-to-bottom with optional AABB broad-phase
 *    culling prior to exact narrow-phase containment testing. Rasterization
 *    sorts a temporary copy when unsorted, clips each primitive's AABB to
 *    canvas bounds, and composites pixel centers using alpha blending.
 */

/**
 * STUDENT NAME: Henrique Gala
 * STUDENT NUMBER: 131898
 * STUDENT NAME: Tomás Marques
 * STUDENT NUMBER: 132163
 */

#include "vector_scene.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "primitive_internal.h"

// ============================================================================
// CONCRETE STRUCT LAYOUT (OPAQUE ADT)
// ============================================================================

/**
 * @brief Concrete structure definition for VectorScene.
 * Hidden from vector_scene.h to enforce encapsulation.
 */
struct _VectorScene {
  int width;              /**< Canvas width in pixels */
  int height;             /**< Canvas height in pixels */
  Color bg_color;         /**< Default background color */
  Primitive **primitives; /**< Dynamic array of pointers to Primitive */
  size_t count;           /**< Current number of primitives in scene */
  size_t capacity;        /**< Allocated capacity for primitives array */
  int next_auto_id;       /**< Auto-increment ID generator */
  bool is_sorted; /**< True if primitives are sorted by ascending z_index */
};

/**
 * @details
 *
 * INITIAL_SCENE_CAPACITY (8):
 * Initial power-of-two allocation for the primitive pointer array, avoiding
 * immediate heap reallocations for small scenes while keeping overhead low.
 */
#define INITIAL_SCENE_CAPACITY 8

// ============================================================================
// HELPER FUNCTIONS (PROVIDED TO STUDENTS)
// ============================================================================

/**
 * @brief Helper to write an RGB pixel buffer to binary PPM file (P6 format).
 */
static bool save_ppm_image(const char *filename, int width, int height,
                           const uint8_t *pixel_buffer) {
  if (!filename || !pixel_buffer || width <= 0 || height <= 0) {
    return false;
  }

  FILE *file = fopen(filename, "wb");
  if (!file) {
    return false;
  }

  fprintf(file, "P6\n%d %d\n255\n", width, height);

  size_t total_bytes = (size_t)width * height * 3;
  size_t written = fwrite(pixel_buffer, 1, total_bytes, file);
  fclose(file);

  return written == total_bytes;
}

// ============================================================================
// ACCESSORS / GETTERS (PROVIDED TO STUDENTS)
// ============================================================================

int vector_scene_get_width(const VectorScene *scene) {
  if (!scene) {
    return 0;
  }
  return scene->width;
}

int vector_scene_get_height(const VectorScene *scene) {
  if (!scene) {
    return 0;
  }
  return scene->height;
}

Color vector_scene_get_background_color(const VectorScene *scene) {
  if (!scene) {
    Color black = {0, 0, 0};
    return black;
  }
  return scene->bg_color;
}

size_t vector_scene_get_count(const VectorScene *scene) {
  if (!scene) {
    return 0;
  }
  return scene->count;
}

Primitive *vector_scene_get_primitive_by_index(const VectorScene *scene,
                                               size_t index) {
  if (!scene || index >= scene->count) {
    return NULL;
  }
  return scene->primitives[index];
}

Primitive *vector_scene_get_primitive_by_id(const VectorScene *scene, int id) {
  if (!scene || id < 0) {
    return NULL;
  }

  for (size_t i = 0; i < scene->count; i++) {
    if (scene->primitives[i] && scene->primitives[i]->id == id) {
      return scene->primitives[i];
    }
  }
  return NULL;
}

// ============================================================================
// SCENE LIFECYCLE
// ============================================================================

/**
 * @brief Allocates and initializes a VectorScene with strictly positive canvas
 * dimensions and INITIAL_SCENE_CAPACITY pointer slots. Frees partial
 * allocations and returns NULL on invalid dimensions or allocation failure.
 */
VectorScene *vector_scene_create(int width, int height, Color bg_color) {
  if (width <= 0 || height <= 0) {
    return NULL;
  }

  VectorScene *scene = malloc(sizeof(struct _VectorScene));
  if (!scene) {
    return NULL;
  }
  scene->capacity = INITIAL_SCENE_CAPACITY;
  scene->width = width;
  scene->height = height;
  scene->bg_color = bg_color;
  scene->count = 0;
  scene->next_auto_id = 0;
  scene->is_sorted = true;

  scene->primitives = malloc(INITIAL_SCENE_CAPACITY * sizeof(Primitive *));
  if (!scene->primitives) {
    free(scene);
    return NULL;
  }

  return scene;
}

/**
 * @brief Safely frees a VectorScene and all owned Primitive instances.
 * Handles NULL inputs gracefully and deallocates the internal pointer array
 * before freeing the scene structure itself.
 */
void vector_scene_destroy(VectorScene *scene) {
  if (!scene) {
    return;
  }

  while (scene->count > 0) {
    scene->count--;
    primitive_destroy(scene->primitives[scene->count]);
  }

  free(scene->primitives);
  free(scene);
}

// ============================================================================
// COLLECTION MANAGEMENT
// ============================================================================

/**
 * @brief Appends a primitive to the scene, doubling array capacity on overflow
 * and assigning a unique non-negative ID if p->id < 0. Ensures the primitive's
 * AABB is synchronized and invalidates is_sorted if inserted out of z-order.
 */
int vector_scene_add_primitive(VectorScene *scene, Primitive *p) {
  if (!scene || !p) {
    return -1;
  }

  // Assign to temp first so that if realloc fails (returns NULL), the
  // original primitives pointer is preserved, preventing a memory leak.
  if (scene->count == scene->capacity) {
    size_t temp_size = scene->capacity * 2;
    Primitive **temp =
        realloc(scene->primitives, temp_size * sizeof(Primitive *));
    if (temp != NULL) {
      scene->capacity = temp_size;
      scene->primitives = temp;
    } else {
      return -1;
    }
  }

  // Advance next_auto_id past any existing IDs to guarantee uniqueness.
  if (p->id < 0) {
    while (vector_scene_get_primitive_by_id(scene, scene->next_auto_id) !=
           NULL) {
      scene->next_auto_id++;
    }
    p->id = scene->next_auto_id++;
  } else if (p->id >= scene->next_auto_id) {
    scene->next_auto_id = p->id + 1;
  }

  primitive_update_aabb(p);

  if (scene->count > 0 &&
      primitive_get_z_index(p) <
          primitive_get_z_index(scene->primitives[scene->count - 1])) {
    scene->is_sorted = false;
  }

  scene->primitives[scene->count] = p;
  scene->count++;

  return p->id;
}

/**
 * @brief Removes and destroys the primitive matching id, shifting subsequent
 * pointers left to preserve relative order. Restores is_sorted when fewer than
 * two primitives remain; returns false on invalid inputs or missing ID.
 */
bool vector_scene_remove_primitive(VectorScene *scene, int id) {
  if (!scene || id < 0) {
    return false;
  }

  for (size_t i = 0; i < scene->count; i++) {
    if (primitive_get_id(scene->primitives[i]) == id) {
      scene->count--;
      primitive_destroy(scene->primitives[i]);

      // Shift trailing elements left to keep relative draw/z-order intact.
      for (size_t j = i; j < scene->count; j++) {
        scene->primitives[j] = scene->primitives[j + 1];
      }

      if (scene->count < 2)
        scene->is_sorted = true;

      return true;
    }
  }

  return false;
}
// ============================================================================
// MANIPULATION AND TRANSFORMATIONS
// ============================================================================

/**
 * @brief Translates the primitive identified by id by (dx, dy), invalidating
 * its cached AABB via primitive_translate. Returns false if scene is NULL or
 * the ID is not found.
 */
bool vector_scene_translate_primitive(VectorScene *scene, int id, double dx,
                                      double dy) {
  if (!scene) {
    return false;
  }

  Primitive *p = vector_scene_get_primitive_by_id(scene, id);
  if (p != NULL) {
    primitive_translate(p, dx, dy);
    return true;
  }
  return false;
}

/**
 * @brief Updates the z_index of the primitive identified by id and invalidates
 * is_sorted when the scene contains multiple primitives. Returns false if
 * scene is NULL or the ID is not found.
 */
bool vector_scene_set_z_index(VectorScene *scene, int id, int new_z_index) {
  if (!scene) {
    return false;
  }

  Primitive *p = vector_scene_get_primitive_by_id(scene, id);
  if (p != NULL) {
    p->z_index = new_z_index;
    if (scene->count > 1) {
      scene->is_sorted = false;
    }
    return true;
  }
  return false;
}

// ============================================================================
// SPATIAL SELECTION AND SORTING
// ============================================================================

/**
 * @brief Sorts an array of primitive pointers in-place by ascending z_index
 * using O(N^2) Insertion Sort, recording comparison and shift counts into
 * stats when non-NULL.
 */
static void insertion_sort_by_z(Primitive **arr, size_t count,
                                SortStats *stats) {

  if (count < 2) {
    return;
  }

  for (size_t i = 1; i < count; i++) {
    Primitive *key = arr[i];
    size_t j = i;
    while (j > 0) {
      if (stats)
        stats->comparisons++;
      if (arr[j - 1]->z_index > key->z_index) {
        arr[j] = arr[j - 1];
        if (stats)
          stats->swaps++;
        j--;
      } else {
        break;
      }
    }
    if (j != i) {
      arr[j] = key;
    }
  }
}

/**
 * @brief Stably merges two sorted subarrays [left..mid] and [mid+1..right] by
 * ascending z_index using temp_arr, favoring the left subarray on ties and
 * updating stats counters when non-NULL.
 */
static void merge_by_z(Primitive **arr, Primitive **temp_arr, size_t left,
                       size_t mid, size_t right, SortStats *stats) {

  size_t i = left;
  size_t j = mid + 1;
  size_t w = left;

  while (i <= mid && j <= right) {
    if (stats)
      stats->comparisons++;
    if (arr[i]->z_index > arr[j]->z_index) {
      temp_arr[w] = arr[j];
      j++;
      if (stats)
        stats->swaps++;
    } else {
      temp_arr[w] = arr[i];
      i++;
      if (stats)
        stats->swaps++;
    }
    w++;
  }

  while (i <= mid) {
    if (stats)
      stats->swaps++;
    temp_arr[w] = arr[i];
    w++;
    i++;
  }
  while (j <= right) {
    if (stats)
      stats->swaps++;
    temp_arr[w] = arr[j];
    w++;
    j++;
  }

  for (i = left; i <= right; i++) {
    if (stats)
      stats->swaps++;
    arr[i] = temp_arr[i];
  }
}

/**
 * @brief Recursively sorts arr[left..right] by ascending z_index using stable
 * O(N log N) MergeSort and auxiliary buffer temp_arr, forwarding metric
 * tracking to stats when non-NULL.
 */
static void merge_sort_by_z(Primitive **arr, Primitive **temp_arr, size_t left,
                            size_t right, SortStats *stats) {

  if (left >= right) {
    return;
  }

  size_t mid = ((right - left) / 2) + left;

  merge_sort_by_z(arr, temp_arr, left, mid, stats);
  merge_sort_by_z(arr, temp_arr, mid + 1, right, stats);

  merge_by_z(arr, temp_arr, left, mid, right, stats);
}

/**
 * @brief Sorts scene primitives by ascending z_index using either Insertion
 * Sort or MergeSort, resetting stats beforehand and setting is_sorted to true
 * on completion. Preserves scene state if auxiliary allocation fails.
 */
void vector_scene_sort_by_z(VectorScene *scene, bool use_fast_sort,
                            SortStats *stats) {
  if (stats) {
    stats->swaps = 0;
    stats->comparisons = 0;
  }

  if (scene == NULL) {
    return;
  }

  if (scene->count < 2) {
    scene->is_sorted = true;
    return;
  }

  if (!use_fast_sort) {
    insertion_sort_by_z(scene->primitives, scene->count, stats);
    scene->is_sorted = true;
    return;
  }

  Primitive **temp_arr = malloc(scene->count * sizeof(Primitive *));
  if (!temp_arr) {
    return;
  }

  merge_sort_by_z(scene->primitives, temp_arr, 0, scene->count - 1, stats);
  free(temp_arr);
  scene->is_sorted = true;
}

/**
 * @brief Finds the topmost primitive containing pt by scanning backwards from
 * the end of the array, enabling immediate return when is_sorted is true and
 * optional AABB broad-phase culling when is_opt is enabled. Resets and records
 * test counts in stats when non-NULL.
 */
Primitive *vector_scene_pick_top_primitive(const VectorScene *scene, Point pt,
                                           bool is_opt, PickStats *stats) {
  if (stats) {
    stats->aabb_tests = 0;
    stats->exact_tests = 0;
  }

  if (!scene) {
    return NULL;
  }

  Primitive *best = NULL;
  int best_z = 0;

  for (size_t i = scene->count; i-- > 0;) {
    Primitive *p = scene->primitives[i];
    int p_z = primitive_get_z_index(p);

    // When unsorted, skip candidates with z_index <= best_z because later
    // array indices win z-index ties (topmost draw order).
    if (!scene->is_sorted && best != NULL && p_z <= best_z) {
      continue;
    }

    if (is_opt) {
      if (stats) {
        stats->aabb_tests++;
      }
      BoundingBox box = primitive_get_aabb(p);
      if (pt.x < box.min.x || pt.x > box.max.x || pt.y < box.min.y ||
          pt.y > box.max.y) {
        continue;
      }
    }

    if (stats) {
      stats->exact_tests++;
    }
    if (primitive_contains_point(p, pt)) {
      if (scene->is_sorted) {
        return p;
      }
      best = p;
      best_z = p_z;
    }
  }

  return best;
}

// ============================================================================
// RENDERING / RASTERIZATION
// ============================================================================

/**
 * @brief Rasterizes the scene back-to-front into an RGB framebuffer and writes
 * the result to a binary PPM file. Sorts a temporary pointer copy if unsorted,
 * skips fully transparent or off-screen primitives, clips iteration to AABB
 * bounds, and blends pixel centers (+0.5) by alpha.
 */
bool vector_scene_render(const VectorScene *scene,
                         const char *output_filename) {
  if (!scene || !output_filename) {
    return false;
  }

  size_t num_pixels = (size_t)scene->width * (size_t)scene->height;
  uint8_t *buffer = malloc(num_pixels * 3);
  if (!buffer) {
    return false;
  }

  for (size_t i = 0; i < num_pixels; i++) {
    buffer[i * 3] = scene->bg_color.r;
    buffer[i * 3 + 1] = scene->bg_color.g;
    buffer[i * 3 + 2] = scene->bg_color.b;
  }

  Primitive **render_list = scene->primitives;
  Primitive **sorted_copy = NULL;

  // Sort a temporary shallow copy when unsorted to keep const scene intact
  // while preserving painter's algorithm draw order.
  if (!scene->is_sorted && scene->count >= 2) {
    sorted_copy = malloc(scene->count * sizeof(Primitive *));
    Primitive **temp_arr = malloc(scene->count * sizeof(Primitive *));
    if (!sorted_copy || !temp_arr) {
      free(sorted_copy);
      free(temp_arr);
      free(buffer);
      return false;
    }
    memcpy(sorted_copy, scene->primitives, scene->count * sizeof(Primitive *));
    merge_sort_by_z(sorted_copy, temp_arr, 0, scene->count - 1, NULL);
    free(temp_arr);
    render_list = sorted_copy;
  }

  for (size_t i = 0; i < scene->count; i++) {
    Primitive *p = render_list[i];
    double al = primitive_get_alpha(p);
    if (al <= 0.0) {
      continue;
    }

    BoundingBox bx = primitive_get_aabb(p);
    if (bx.max.x < 0.0 || bx.min.x >= (double)scene->width || bx.max.y < 0.0 ||
        bx.min.y >= (double)scene->height) {
      continue;
    }

    int x_min = (bx.min.x <= 0.0) ? 0 : (int)floor(bx.min.x);
    int x_max = (bx.max.x >= (double)(scene->width - 1)) ? (scene->width - 1)
                                                         : (int)floor(bx.max.x);
    int y_min = (bx.min.y <= 0.0) ? 0 : (int)floor(bx.min.y);
    int y_max = (bx.max.y >= (double)(scene->height - 1))
                    ? (scene->height - 1)
                    : (int)floor(bx.max.y);

    Color col = primitive_get_color(p);

    for (int y = y_min; y <= y_max; y++) {
      for (int x = x_min; x <= x_max; x++) {
        // Sample at pixel center (+0.5) for symmetric rasterization.
        Point center = {(double)x + 0.5, (double)y + 0.5};

        if (primitive_contains_point(p, center)) {
          size_t idx = ((size_t)y * (size_t)scene->width + (size_t)x) * 3;
          buffer[idx] = (uint8_t)((col.r * al) + (buffer[idx] * (1.0 - al)));
          buffer[idx + 1] =
              (uint8_t)((col.g * al) + (buffer[idx + 1] * (1.0 - al)));
          buffer[idx + 2] =
              (uint8_t)((col.b * al) + (buffer[idx + 2] * (1.0 - al)));
        }
      }
    }
  }

  free(sorted_copy);
  bool suc =
      save_ppm_image(output_filename, scene->width, scene->height, buffer);
  free(buffer);
  return suc;
}

// ============================================================================
// FILE INPUT / OUTPUT (PROVIDED TO STUDENTS)
// ============================================================================

bool vector_scene_save_text(const VectorScene *scene, const char *filename) {
  if (!scene || !filename) {
    return false;
  }

  FILE *file = fopen(filename, "w");
  if (!file) {
    return false;
  }

  Color bg = scene->bg_color;
  fprintf(file, "SCENE %d %d %d %d %d\n", scene->width, scene->height, bg.r,
          bg.g, bg.b);

  for (size_t i = 0; i < scene->count; i++) {
    Primitive *p = scene->primitives[i];
    if (!p) {
      continue;
    }

    Color c = p->color;

    switch (p->type) {
    case PRIM_CIRCLE:
      fprintf(file, "CIRC %d %d %d %d %d %.3f %.2f %.2f %.2f\n", p->id,
              p->z_index, c.r, c.g, c.b, p->alpha, p->geom.circle.center.x,
              p->geom.circle.center.y, p->geom.circle.radius);
      break;

    case PRIM_RECTANGLE:
      fprintf(file, "RECT %d %d %d %d %d %.3f %.2f %.2f %.2f %.2f\n", p->id,
              p->z_index, c.r, c.g, c.b, p->alpha, p->geom.rectangle.top_left.x,
              p->geom.rectangle.top_left.y, p->geom.rectangle.width,
              p->geom.rectangle.height);
      break;

    case PRIM_SEGMENT:
      fprintf(file, "SEG %d %d %d %d %d %.3f %.2f %.2f %.2f %.2f\n", p->id,
              p->z_index, c.r, c.g, c.b, p->alpha, p->geom.segment.p1.x,
              p->geom.segment.p1.y, p->geom.segment.p2.x, p->geom.segment.p2.y);
      break;

    case PRIM_POLYGON:
      fprintf(file, "POLY %d %d %d %d %d %.3f %zu", p->id, p->z_index, c.r, c.g,
              c.b, p->alpha, p->geom.polygon.num_vertices);

      for (size_t v = 0; v < p->geom.polygon.num_vertices; v++) {
        fprintf(file, " %.2f %.2f", p->geom.polygon.vertices[v].x,
                p->geom.polygon.vertices[v].y);
      }
      fprintf(file, "\n");
      break;
    }
  }

  fclose(file);
  return true;
}

VectorScene *vector_scene_load_text(const char *filename) {
  if (!filename) {
    return NULL;
  }

  FILE *file = fopen(filename, "r");
  if (!file) {
    return NULL;
  }

  char line[1024];
  VectorScene *scene = NULL;

  while (fgets(line, sizeof(line), file)) {
    if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') {
      continue;
    }

    char tag[16];
    if (sscanf(line, "%15s", tag) != 1) {
      continue;
    }

    if (strcmp(tag, "SCENE") == 0 && scene == NULL) {
      int w, h, r, g, b;
      if (sscanf(line, "SCENE %d %d %d %d %d", &w, &h, &r, &g, &b) == 5) {
        Color bg = {(uint8_t)r, (uint8_t)g, (uint8_t)b};
        scene = vector_scene_create(w, h, bg);
      }
    } else if (scene != NULL) {
      int id, z_index, r, g, b;
      double alpha;

      if (strcmp(tag, "CIRC") == 0) {
        double cx, cy, radius;
        if (sscanf(line, "CIRC %d %d %d %d %d %lf %lf %lf %lf", &id, &z_index,
                   &r, &g, &b, &alpha, &cx, &cy, &radius) == 9) {
          Point center = {cx, cy};
          Color color = {(uint8_t)r, (uint8_t)g, (uint8_t)b};
          Primitive *p = primitive_create_circle(id, center, radius, color,
                                                 alpha, z_index);
          if (p && vector_scene_add_primitive(scene, p) < 0) {
            primitive_destroy(p);
          }
        }
      } else if (strcmp(tag, "RECT") == 0) {
        double x, y, w, h;
        if (sscanf(line, "RECT %d %d %d %d %d %lf %lf %lf %lf %lf", &id,
                   &z_index, &r, &g, &b, &alpha, &x, &y, &w, &h) == 10) {
          Point top_left = {x, y};
          Color color = {(uint8_t)r, (uint8_t)g, (uint8_t)b};
          Primitive *p = primitive_create_rectangle(id, top_left, w, h, color,
                                                    alpha, z_index);
          if (p && vector_scene_add_primitive(scene, p) < 0) {
            primitive_destroy(p);
          }
        }
      } else if (strcmp(tag, "SEG") == 0) {
        double x1, y1, x2, y2;
        if (sscanf(line, "SEG %d %d %d %d %d %lf %lf %lf %lf %lf", &id,
                   &z_index, &r, &g, &b, &alpha, &x1, &y1, &x2, &y2) == 10) {
          Point p1 = {x1, y1};
          Point p2 = {x2, y2};
          Color color = {(uint8_t)r, (uint8_t)g, (uint8_t)b};
          Primitive *p =
              primitive_create_segment(id, p1, p2, color, alpha, z_index);
          if (p && vector_scene_add_primitive(scene, p) < 0) {
            primitive_destroy(p);
          }
        }
      } else if (strcmp(tag, "POLY") == 0) {
        size_t num_verts;
        int offset = 0;
        int read_header =
            sscanf(line, "POLY %d %d %d %d %d %lf %zu%n", &id, &z_index, &r, &g,
                   &b, &alpha, &num_verts, &offset);
        if (read_header == 7) {
          Color color = {(uint8_t)r, (uint8_t)g, (uint8_t)b};
          Primitive *p = primitive_create_polygon(id, color, alpha, z_index);
          if (p) {
            char *ptr = line + offset;
            bool poly_ok = true;
            for (size_t v = 0; v < num_verts; v++) {
              double vx, vy;
              int step = 0;
              if (sscanf(ptr, "%lf %lf%n", &vx, &vy, &step) == 2 &&
                  polygon_add_vertex(p, (Point){vx, vy})) {
                ptr += step;
              } else {
                poly_ok = false;
                break;
              }
            }
            if (!poly_ok || vector_scene_add_primitive(scene, p) < 0) {
              primitive_destroy(p);
            }
          }
        }
      }
    }
  }

  fclose(file);
  return scene;
}
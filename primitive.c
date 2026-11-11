/**
 * @file primitive.c
 * @brief Implementation of the Primitive ADT (2D Vector Objects)
 *
 * Algoritmos e Estruturas de Dados 2026/2027
 * Departamento de Electrónica, Telecomunicações e Informática - UA
 *
 * @details
 *
 * 1. Tagged Union (Discriminated Union):
 *    All primitive shapes share the same memory layout via a union, as a single
 *    instance cannot simultaneously represent multiple geometry types.
 *    An explicit `type` tag (enum) discriminates which union member is active
 *    at runtime.
 *
 * 2. Dynamic Memory Allocation (Polygon-only):
 *    Since polygons support a variable number of vertices, they are the only
 *    shape requiring heap allocation for vertex data.
 *    Consequently, `primitive_destroy` only executes explicit heap
 *    deallocation for polygon types.
 *
 * 3. Lazy Evaluation (AABB Caching):
 *    Modifying a primitive invalidates its cached bounding box by setting
 *    `is_aabb_dirty = true`. Computation of the exact AABB is deferred until
 *    an explicit read operation occurs, avoiding redundant spatial calculations
 *    during frequent shape mutations.
 */

/**
 * STUDENT NAME: Henrique Gala
 * STUDENT NUMBER: 131898
 * STUDENT NAME: Tomás Marques
 * STUDENT NUMBER: 132163
 */

#include "primitive.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "primitive_internal.h"

/**
 *  @details
 *
 * SEGMENT_TOLERANCE (2.0):
 * Expands zero-thickness line segments into a 4px total thickness hit-box
 * (+/- 2.0px offset).
 *
 * Used across spatial query functions to:
 * 1. Allow reliable visual selection (picking) without requiring sub-pixel
 * accuracy.
 * 2. Define thick rasterized line borders during PPM image rendering via
 * contains_point testing.
 *
 * MUST remain identical between Broad-phase (AABB) and Narrow-phase
 * (contains_point) to prevent false negatives during selection queries.
 */

#define SEGMENT_TOLERANCE 2.0

/**
 * @details
 *
 * INITIAL_POLYGON_CAPACITY (4):
 * A small power-of-two starting capacity that covers basic polygons (triangles,
 * quadrilaterals) without requiring immediate heap reallocation.
 */
#define INITIAL_POLYGON_CAPACITY 4

// ============================================================================
// HELPER GEOMETRIC MATH FUNCTIONS (PROVIDED)
// ============================================================================

/**
 * @brief Tests exact containment of a point inside a circle.
 */
static bool math_circle_contains_point(Point center, double radius, Point pt) {
  double dx = pt.x - center.x;
  double dy = pt.y - center.y;
  return (dx * dx + dy * dy) <= (radius * radius);
}

/**
 * @brief Tests exact containment of a point inside an axis-aligned rectangle.
 */
static bool math_rect_contains_point(Point top_left, double width,
                                     double height, Point pt) {
  return (pt.x >= top_left.x && pt.x <= (top_left.x + width) &&
          pt.y >= top_left.y && pt.y <= (top_left.y + height));
}

/**
 * @brief Tests exact containment of a point near line segment (with tolerance).
 */
static bool math_segment_contains_point(Point p1, Point p2, double tolerance,
                                        Point pt) {
  double l2 = (p2.x - p1.x) * (p2.x - p1.x) + (p2.y - p1.y) * (p2.y - p1.y);
  if (l2 == 0.0) {
    double dx = pt.x - p1.x;
    double dy = pt.y - p1.y;
    return sqrt(dx * dx + dy * dy) <= tolerance;
  }
  double t =
      ((pt.x - p1.x) * (p2.x - p1.x) + (pt.y - p1.y) * (p2.y - p1.y)) / l2;
  if (t < 0.0) {
    t = 0.0;
  } else if (t > 1.0) {
    t = 1.0;
  }

  double proj_x = p1.x + t * (p2.x - p1.x);
  double proj_y = p1.y + t * (p2.y - p1.y);
  double dx = pt.x - proj_x;
  double dy = pt.y - proj_y;

  return sqrt(dx * dx + dy * dy) <= tolerance;
}

/**
 * @brief Tests containment of point inside polygon using Ray-Casting.
 */
static bool math_polygon_contains_point(const Point *vertices,
                                        size_t num_vertices, Point pt) {
  if (num_vertices < 3 || vertices == NULL) {
    return false;
  }

  bool inside = false;
  for (size_t i = 0, j = num_vertices - 1; i < num_vertices; j = i++) {
    double xi = vertices[i].x, yi = vertices[i].y;
    double xj = vertices[j].x, yj = vertices[j].y;

    bool intersect = ((yi > pt.y) != (yj > pt.y)) &&
                     (pt.x < (xj - xi) * (pt.y - yi) / (yj - yi) + xi);
    if (intersect) {
      inside = !inside;
    }
  }
  return inside;
}

// ============================================================================
// INTERNAL AUXILIARY FUNCTIONS
// ============================================================================

/**
 * @brief Allocates base Primitive structure and initializes common fields.
 */
static Primitive *primitive_allocate_common(int id, PrimitiveType type,
                                            Color color, double alpha,
                                            int z_index) {
  Primitive *p = calloc(1, sizeof(Primitive));
  if (p == NULL) {
    return NULL;
  }

  p->id = id;
  p->type = type;
  p->color = color;
  p->alpha = alpha;
  p->z_index = z_index;
  p->is_aabb_dirty = true;
  p->aabb.min = (Point){0.0, 0.0};
  p->aabb.max = (Point){0.0, 0.0};

  return p;
}

/**
 * @brief Returns true if alpha is within the inclusive range [0.0, 1.0],
 * ensuring that NaN values evaluate to false and are safely rejected.
 */
static bool is_valid_alpha(double alpha) {
  return (alpha >= 0.0 && alpha <= 1.0);
}

// ============================================================================
// INSPECTION / GETTER FUNCTIONS (PROVIDED TO STUDENTS)
// ============================================================================

int primitive_get_id(const Primitive *p) {
  if (p == NULL)
    return -1;
  return p->id;
}

PrimitiveType primitive_get_type(const Primitive *p) {
  assert(p != NULL && "Primitive pointer is NULL");

  return p->type;
}

int primitive_get_z_index(const Primitive *p) {
  if (p == NULL)
    return 0;
  return p->z_index;
}

Color primitive_get_color(const Primitive *p) {
  if (p == NULL) {
    Color black = {0, 0, 0};
    return black;
  }
  return p->color;
}

double primitive_get_alpha(const Primitive *p) {
  if (p == NULL)
    return 0.0;
  return p->alpha;
}

BoundingBox primitive_get_aabb(Primitive *p) {
  assert(p != NULL && "Primitive pointer is NULL");

  // Force AABB update
  if (p->is_aabb_dirty) {
    primitive_update_aabb(p);
  }
  return p->aabb;
}

size_t polygon_get_num_vertices(const Primitive *p) {
  if (p == NULL || p->type != PRIM_POLYGON)
    return 0;
  return p->geom.polygon.num_vertices;
}

// ============================================================================
// CREATION AND DESTRUCTION FUNCTIONS
// ============================================================================

/**
 * @brief
 * Creates and dynamically allocates a Circle primitive. Safely rejects NaN
 * values.
 */
Primitive *primitive_create_circle(int id, Point center, double radius,
                                   Color color, double alpha, int z_index) {
  if (!(radius > 0.0) || !is_valid_alpha(alpha)) {
    return NULL;
  }

  Primitive *p =
      primitive_allocate_common(id, PRIM_CIRCLE, color, alpha, z_index);
  if (p == NULL) {
    return NULL;
  }

  p->geom.circle.center = center;
  p->geom.circle.radius = radius;

  // Automatically calculate initial AABB
  primitive_update_aabb(p);

  return p;
}

/**
 * @brief Creates a Rectangle primitive, validating that dimensions are strictly
 * positive (width/height > 0) and alpha is normalized [0.0, 1.0]. Returns NULL
 * on invalid parameters or allocation failure. Safely rejects NaN values.
 */
Primitive *primitive_create_rectangle(int id, Point top_left, double width,
                                      double height, Color color, double alpha,
                                      int z_index) {
  if (!(width > 0 && height > 0) || !is_valid_alpha(alpha)) {
    return NULL;
  }
  Primitive *p =
      primitive_allocate_common(id, PRIM_RECTANGLE, color, alpha, z_index);
  if (p == NULL) {
    return NULL;
  }

  p->geom.rectangle.top_left = top_left;
  p->geom.rectangle.width = width;
  p->geom.rectangle.height = height;

  primitive_update_aabb(p);

  return p;
}

/**
 * @brief Creates a Segment primitive, validating that alpha is within
 * [0.0, 1.0]. Initializes line endpoints and computes its initial AABB.
 * Safely rejects NaN values.
 */
Primitive *primitive_create_segment(int id, Point p1, Point p2, Color color,
                                    double alpha, int z_index) {
  if (!is_valid_alpha(alpha)) {
    return NULL;
  }
  Primitive *p =
      primitive_allocate_common(id, PRIM_SEGMENT, color, alpha, z_index);
  if (p == NULL) {
    return NULL;
  }

  p->geom.segment.p1 = p1;
  p->geom.segment.p2 = p2;

  primitive_update_aabb(p);

  return p;
}

/**
 * @brief Creates an empty Polygon primitive initialized with 0 vertices and
 * zero capacity. Vertex storage is deferred until vertices are dynamically
 * added via polygon_add_vertex. Safely rejects invalid alpha (including NaN).
 */
Primitive *primitive_create_polygon(int id, Color color, double alpha,
                                    int z_index) {
  if (!is_valid_alpha(alpha)) {
    return NULL;
  }
  Primitive *p =
      primitive_allocate_common(id, PRIM_POLYGON, color, alpha, z_index);
  if (p == NULL) {
    return NULL;
  }

  primitive_update_aabb(p);

  return p;
}

/**
 * @brief Safely frees a primitive instance. Handles NULL inputs gracefully and
 * only releases dynamic heap memory for Polygon vertex arrays, as all other
 * primitives store data inline.
 */
void primitive_destroy(Primitive *p) {
  if (p == NULL) {
    return;
  }

  if (p->type == PRIM_POLYGON) {
    free(p->geom.polygon.vertices);
  }

  free(p);
}

// ============================================================================
// DYNAMIC ARRAY MANIPULATION (POLYGON)
// ============================================================================

/**
 * @brief Adds a vertex to a polygon, dynamically reallocating its vertex array
 * using a growth factor of 2 (starting at initial capacity defined by
 * INITIAL_POLYGON_CAPACITY) when full. Sets is_aabb_dirty to true.
 */
bool polygon_add_vertex(Primitive *p, Point pt) {
  if (p == NULL || p->type != PRIM_POLYGON) {
    return false;
  }

  if (p->geom.polygon.num_vertices >= p->geom.polygon.capacity) {
    size_t new_capacity = 0;
    if (p->geom.polygon.capacity == 0) {
      new_capacity = INITIAL_POLYGON_CAPACITY;
    } else {
      new_capacity = 2 * p->geom.polygon.capacity;
    }

    // Assign to temp first so that if realloc fails (returns NULL), the
    // original vertices pointer is preserved, preventing a memory leak.

    Point *temp =
        realloc(p->geom.polygon.vertices, new_capacity * sizeof(Point));

    if (temp == NULL) {
      return false;
    }

    p->geom.polygon.capacity = new_capacity;
    p->geom.polygon.vertices = temp;
  }

  p->geom.polygon.vertices[p->geom.polygon.num_vertices] = pt;
  p->geom.polygon.num_vertices++;

  p->is_aabb_dirty = true;

  return true;
}

/**
 * @brief Removes a vertex at the specified index by shifting subsequent
 * elements left. Decrements vertex count and sets is_aabb_dirty to true.
 */
bool polygon_remove_vertex(Primitive *p, size_t index) {
  if (p == NULL || p->type != PRIM_POLYGON ||
      index >= p->geom.polygon.num_vertices) {
    return false;
  }

  // Iterating left-to-right shifts elements down into the freed spot;
  // traversing in reverse would duplicate elements and overwrite valid data.

  for (size_t i = index; i < p->geom.polygon.num_vertices - 1; i++) {
    p->geom.polygon.vertices[i] = p->geom.polygon.vertices[i + 1];
  }

  p->is_aabb_dirty = true;
  p->geom.polygon.num_vertices--;

  return true;
}

// ============================================================================
// GEOMETRIC OPERATIONS AND TRANSFORMATIONS
// ============================================================================

/**
 * @brief Recomputes the AABB if marked dirty. Expands segments by
 * SEGMENT_TOLERANCE and sets an inverted AABB (min > max) for empty polygons to
 * guarantee all spatial intersection tests fail, before resetting is_aabb_dirty
 * to false.
 */
void primitive_update_aabb(Primitive *p) {
  if (p == NULL || !p->is_aabb_dirty) {
    return;
  }

  switch (p->type) {
  case PRIM_CIRCLE:
    p->aabb.min.x = p->geom.circle.center.x - p->geom.circle.radius;
    p->aabb.min.y = p->geom.circle.center.y - p->geom.circle.radius;
    p->aabb.max.x = p->geom.circle.center.x + p->geom.circle.radius;
    p->aabb.max.y = p->geom.circle.center.y + p->geom.circle.radius;
    break;

  case PRIM_RECTANGLE:
    p->aabb.min.x = p->geom.rectangle.top_left.x;
    p->aabb.min.y = p->geom.rectangle.top_left.y;
    p->aabb.max.x = p->geom.rectangle.top_left.x + p->geom.rectangle.width;
    p->aabb.max.y = p->geom.rectangle.top_left.y + p->geom.rectangle.height;
    break;

  case PRIM_SEGMENT:
    p->aabb.min.x =
        fmin(p->geom.segment.p1.x, p->geom.segment.p2.x) - SEGMENT_TOLERANCE;
    p->aabb.min.y =
        fmin(p->geom.segment.p1.y, p->geom.segment.p2.y) - SEGMENT_TOLERANCE;
    p->aabb.max.x =
        fmax(p->geom.segment.p1.x, p->geom.segment.p2.x) + SEGMENT_TOLERANCE;
    p->aabb.max.y =
        fmax(p->geom.segment.p1.y, p->geom.segment.p2.y) + SEGMENT_TOLERANCE;
    break;

  case PRIM_POLYGON:
    if (p->geom.polygon.num_vertices == 0) {
      p->aabb.min.x = 0.0;
      p->aabb.min.y = 0.0;
      p->aabb.max.x = -1.0;
      p->aabb.max.y = -1.0;
      break;
    }

    p->aabb.min.x = p->geom.polygon.vertices[0].x;
    p->aabb.min.y = p->geom.polygon.vertices[0].y;
    p->aabb.max.x = p->geom.polygon.vertices[0].x;
    p->aabb.max.y = p->geom.polygon.vertices[0].y;

    for (size_t i = 1; i < p->geom.polygon.num_vertices; i++) {
      p->aabb.min.x = fmin(p->aabb.min.x, p->geom.polygon.vertices[i].x);
      p->aabb.min.y = fmin(p->aabb.min.y, p->geom.polygon.vertices[i].y);
      p->aabb.max.x = fmax(p->aabb.max.x, p->geom.polygon.vertices[i].x);
      p->aabb.max.y = fmax(p->aabb.max.y, p->geom.polygon.vertices[i].y);
    }

    break;
  }

  p->is_aabb_dirty = false;
}

/**
 * @brief Translates a primitive by displacement offsets (dx, dy) across all
 * control points. Invalidates the cached AABB by setting is_aabb_dirty to true.
 */
void primitive_translate(Primitive *p, double dx, double dy) {
  if (p == NULL) {
    return;
  }

  switch (p->type) {
  case PRIM_CIRCLE:
    p->geom.circle.center.x += dx;
    p->geom.circle.center.y += dy;
    break;

  case PRIM_RECTANGLE:
    p->geom.rectangle.top_left.x += dx;
    p->geom.rectangle.top_left.y += dy;
    break;

  case PRIM_SEGMENT:
    p->geom.segment.p1.x += dx;
    p->geom.segment.p2.x += dx;
    p->geom.segment.p1.y += dy;
    p->geom.segment.p2.y += dy;

    break;

  case PRIM_POLYGON:
    for (size_t i = 0; i < p->geom.polygon.num_vertices; i++) {
      p->geom.polygon.vertices[i].x += dx;
      p->geom.polygon.vertices[i].y += dy;
    }

    break;
  }

  p->is_aabb_dirty = true;
}

/**
 * @brief Scales a primitive by a positive factor. Scaling behavior depends on
 * geometry: Circle scales around center, Rectangle scales relative to fixed
 * top_left corner, Segment scales around midpoint, and Polygon scales around
 * its AABB centroid.
 */
void primitive_scale(Primitive *p, double factor) {
  if (p == NULL || !(factor > 0.0)) {
    return;
  }

  switch (p->type) {
  case PRIM_CIRCLE:
    p->geom.circle.radius *= factor;
    break;

  case PRIM_RECTANGLE:
    p->geom.rectangle.width *= factor;
    p->geom.rectangle.height *= factor;
    break;

  case PRIM_SEGMENT: {
    double mx = (p->geom.segment.p1.x + p->geom.segment.p2.x) / 2;
    double my = (p->geom.segment.p1.y + p->geom.segment.p2.y) / 2;

    p->geom.segment.p1.x = mx + (p->geom.segment.p1.x - mx) * factor;
    p->geom.segment.p2.x = mx + (p->geom.segment.p2.x - mx) * factor;
    p->geom.segment.p1.y = my + (p->geom.segment.p1.y - my) * factor;
    p->geom.segment.p2.y = my + (p->geom.segment.p2.y - my) * factor;

    break;
  }

  case PRIM_POLYGON: {
    if (p->geom.polygon.num_vertices == 0) {
      break;
    }

    // Update AABB first to ensure centroid coordinates (cx, cy) are computed
    // using up-to-date bounding limits if the geometry was previously modified.

    primitive_update_aabb(p);

    double cx = (p->aabb.min.x + p->aabb.max.x) / 2.0;
    double cy = (p->aabb.min.y + p->aabb.max.y) / 2.0;

    for (size_t i = 0; i < p->geom.polygon.num_vertices; i++) {
      p->geom.polygon.vertices[i].x =
          cx + (p->geom.polygon.vertices[i].x - cx) * factor;
      p->geom.polygon.vertices[i].y =
          cy + (p->geom.polygon.vertices[i].y - cy) * factor;
    }

    break;
  }
  }

  p->is_aabb_dirty = true;
}

/**
 * @brief Performs narrow-phase point containment testing using
 * geometry-specific math functions. Returns false if input pointer is NULL.
 */
bool primitive_contains_point(const Primitive *p, Point pt) {
  if (p == NULL) {
    return false;
  }

  // Narrow-phase exact geometric test dispatch
  switch (p->type) {
  case PRIM_CIRCLE:
    return math_circle_contains_point(p->geom.circle.center,
                                      p->geom.circle.radius, pt);

  case PRIM_RECTANGLE:
    return math_rect_contains_point(p->geom.rectangle.top_left,
                                    p->geom.rectangle.width,
                                    p->geom.rectangle.height, pt);

  case PRIM_SEGMENT:
    return math_segment_contains_point(p->geom.segment.p1, p->geom.segment.p2,
                                       SEGMENT_TOLERANCE, pt);

  case PRIM_POLYGON:
    return math_polygon_contains_point(p->geom.polygon.vertices,
                                       p->geom.polygon.num_vertices, pt);
  }

  return false;
}

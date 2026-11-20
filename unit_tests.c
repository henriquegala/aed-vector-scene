/**
 * @file unit_tests.c
 * @brief Unit test suite for Primitive and VectorScene ADTs (Phases 1-5)
 *
 * Algoritmos e Estruturas de Dados 2026/2027
 * Departamento de Electrónica, Telecomunicações e Informática - UA
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "primitive_internal.h"
#include "vector_scene.h"

// ============================================================================
// LIGHTWEIGHT UNIT TEST FRAMEWORK
// ============================================================================

static int g_tests_run = 0;
static int g_tests_passed = 0;
static int g_tests_failed = 0;

#define TEST_ASSERT(cond, msg)                                                 \
  do {                                                                         \
    g_tests_run++;                                                             \
    if (cond) {                                                                \
      g_tests_passed++;                                                        \
    } else {                                                                   \
      g_tests_failed++;                                                        \
      printf("  [FAIL] %s (Line %d): %s\n", __func__, __LINE__, msg);          \
    }                                                                          \
  } while (0)

#define TEST_ASSERT_NOT_NULL(ptr, msg) TEST_ASSERT((ptr) != NULL, msg)
#define TEST_ASSERT_NULL(ptr, msg) TEST_ASSERT((ptr) == NULL, msg)

#define TEST_ASSERT_INT_EQ(expected, actual, msg)                              \
  do {                                                                         \
    int _exp = (expected);                                                     \
    int _act = (actual);                                                       \
    char _buf[256];                                                            \
    snprintf(_buf, sizeof(_buf), "%s (Expected: %d, Got: %d)", msg, _exp,      \
             _act);                                                            \
    TEST_ASSERT(_exp == _act, _buf);                                           \
  } while (0)

#define TEST_ASSERT_SIZE_EQ(expected, actual, msg)                             \
  do {                                                                         \
    size_t _exp = (expected);                                                  \
    size_t _act = (actual);                                                    \
    char _buf[256];                                                            \
    snprintf(_buf, sizeof(_buf), "%s (Expected: %zu, Got: %zu)", msg, _exp,    \
             _act);                                                            \
    TEST_ASSERT(_exp == _act, _buf);                                           \
  } while (0)

#define TEST_ASSERT_DOUBLE_NEAR(expected, actual, tol, msg)                    \
  do {                                                                         \
    double _exp = (expected);                                                  \
    double _act = (actual);                                                    \
    double _diff = fabs(_exp - _act);                                          \
    char _buf[256];                                                            \
    snprintf(_buf, sizeof(_buf), "%s (Expected: %.3f, Got: %.3f)", msg, _exp,  \
             _act);                                                            \
    TEST_ASSERT(_diff <= (tol), _buf);                                         \
  } while (0)

// ============================================================================
// PHASE 1 TESTS: CONSTRUCTORS & DESTRUCTION (PRIMITIVE)
// ============================================================================

static void test_phase1_primitive_constructors(void) {
  printf("\n--- Running Phase 1 Tests: Constructors & Destruction ---\n");

  Color red = {255, 0, 0};
  Point center = {10.0, 20.0};
  Primitive *c = primitive_create_circle(1, center, 5.0, red, 1.0, 10);
  TEST_ASSERT_NOT_NULL(c, "Circle allocation failed");
  if (c) {
    TEST_ASSERT_INT_EQ(1, c->id, "Circle ID match");
    TEST_ASSERT_INT_EQ(PRIM_CIRCLE, c->type, "Circle type tag match");
    TEST_ASSERT_DOUBLE_NEAR(10.0, c->geom.circle.center.x, 0.001,
                            "Circle center x");
    TEST_ASSERT_DOUBLE_NEAR(5.0, c->geom.circle.radius, 0.001, "Circle radius");
    primitive_destroy(c);
  }

  Point top_left = {5.0, 5.0};
  Primitive *r =
      primitive_create_rectangle(2, top_left, 20.0, 10.0, red, 0.8, 5);
  TEST_ASSERT_NOT_NULL(r, "Rectangle allocation failed");
  if (r) {
    TEST_ASSERT_INT_EQ(2, r->id, "Rectangle ID match");
    TEST_ASSERT_INT_EQ(PRIM_RECTANGLE, r->type, "Rectangle type tag match");
    TEST_ASSERT_DOUBLE_NEAR(20.0, r->geom.rectangle.width, 0.001,
                            "Rectangle width");
    primitive_destroy(r);
  }

  Point p1 = {0.0, 0.0}, p2 = {10.0, 10.0};
  Primitive *s = primitive_create_segment(3, p1, p2, red, 1.0, 2);
  TEST_ASSERT_NOT_NULL(s, "Segment allocation failed");
  if (s) {
    TEST_ASSERT_INT_EQ(3, s->id, "Segment ID match");
    TEST_ASSERT_INT_EQ(PRIM_SEGMENT, s->type, "Segment type tag match");
    primitive_destroy(s);
  }

  Primitive *poly = primitive_create_polygon(4, red, 0.5, 1);
  TEST_ASSERT_NOT_NULL(poly, "Polygon allocation failed");
  if (poly) {
    TEST_ASSERT_INT_EQ(4, poly->id, "Polygon ID match");
    TEST_ASSERT_INT_EQ(PRIM_POLYGON, poly->type, "Polygon type tag match");
    TEST_ASSERT_SIZE_EQ(0, poly->geom.polygon.num_vertices,
                        "Initial vertices count == 0");
    primitive_destroy(poly);
  }

  // --- Circle validations ---
  TEST_ASSERT_NULL(primitive_create_circle(5, center, -2.0, red, 1.0, 1),
                   "Circle rejects negative radius");
  TEST_ASSERT_NULL(primitive_create_circle(5, center, 0.0, red, 1.0, 1),
                   "Circle rejects radius == 0.0");
  TEST_ASSERT_NULL(primitive_create_circle(5, center, NAN, red, 1.0, 1),
                   "Circle rejects radius == NAN");
  TEST_ASSERT_NULL(primitive_create_circle(5, center, 5.0, red, -0.01, 1),
                   "Circle rejects alpha < 0.0");
  TEST_ASSERT_NULL(primitive_create_circle(5, center, 5.0, red, 1.01, 1),
                   "Circle rejects alpha > 1.0");
  TEST_ASSERT_NULL(primitive_create_circle(5, center, 5.0, red, NAN, 1),
                   "Circle rejects alpha == NAN");

  // --- Rectangle validations ---
  TEST_ASSERT_NULL(
      primitive_create_rectangle(6, top_left, -4.0, 5.0, red, 0.5, 5),
      "Rectangle rejects negative width");
  TEST_ASSERT_NULL(
      primitive_create_rectangle(6, top_left, 0.0, 5.0, red, 0.5, 5),
      "Rectangle rejects width == 0.0");
  TEST_ASSERT_NULL(
      primitive_create_rectangle(6, top_left, 5.0, -5.0, red, 0.7, 5),
      "Rectangle rejects negative height");
  TEST_ASSERT_NULL(
      primitive_create_rectangle(6, top_left, 5.0, 0.0, red, 0.7, 5),
      "Rectangle rejects height == 0.0");
  TEST_ASSERT_NULL(
      primitive_create_rectangle(6, top_left, NAN, 5.0, red, 0.5, 5),
      "Rectangle rejects width == NAN");
  TEST_ASSERT_NULL(
      primitive_create_rectangle(6, top_left, 5.0, NAN, red, 0.7, 5),
      "Rectangle rejects height == NAN");
  TEST_ASSERT_NULL(
      primitive_create_rectangle(6, top_left, 5.0, 7.0, red, -0.01, 5),
      "Rectangle rejects alpha < 0.0");
  TEST_ASSERT_NULL(
      primitive_create_rectangle(6, top_left, 5.0, 7.0, red, 1.01, 5),
      "Rectangle rejects alpha > 1.0");
  TEST_ASSERT_NULL(
      primitive_create_rectangle(6, top_left, 5.0, 7.0, red, NAN, 5),
      "Rectangle rejects alpha == NAN");

  // --- Segment validations ---
  TEST_ASSERT_NULL(primitive_create_segment(7, p1, p2, red, -0.1, 1),
                   "Segment rejects alpha < 0.0");
  TEST_ASSERT_NULL(primitive_create_segment(7, p1, p2, red, 1.1, 1),
                   "Segment rejects alpha > 1.0");
  TEST_ASSERT_NULL(primitive_create_segment(7, p1, p2, red, NAN, 1),
                   "Segment rejects alpha == NAN");

  // --- Polygon validations ---
  TEST_ASSERT_NULL(primitive_create_polygon(8, red, -0.1, 1),
                   "Polygon rejects alpha < 0.0");
  TEST_ASSERT_NULL(primitive_create_polygon(8, red, 1.1, 1),
                   "Polygon rejects alpha > 1.0");
  TEST_ASSERT_NULL(primitive_create_polygon(8, red, NAN, 1),
                   "Polygon rejects alpha == NAN");

  primitive_destroy(NULL); // Safe destroy check
}

// ============================================================================
// PHASE 2 TESTS: DYNAMIC VERTEX ARRAY MANIPULATION (POLYGON)
// ============================================================================

static void test_phase2_polygon_manipulation(void) {
  printf("\n--- Running Phase 2 Tests: Polygon Dynamic Array ---\n");

  Color blue = {0, 0, 255};
  Primitive *poly = primitive_create_polygon(10, blue, 1.0, 1);
  Primitive *poly_oneV = primitive_create_polygon(11, blue, 1.0, 1);
  Primitive *poly_stress = primitive_create_polygon(12, blue, 1.0, 1);
  TEST_ASSERT_NOT_NULL(poly, "Polygon creation");

  Point v1 = {0.0, 0.0}, v2 = {10.0, 0.0}, v3 = {5.0, 10.0}, v4 = {0.0, 5.0};
  TEST_ASSERT(polygon_add_vertex(poly, v1), "Add vertex 1");
  TEST_ASSERT(polygon_add_vertex(poly, v2), "Add vertex 2");
  TEST_ASSERT(polygon_add_vertex(poly, v3), "Add vertex 3");
  TEST_ASSERT(polygon_add_vertex(poly, v4), "Add vertex 4");

  TEST_ASSERT_SIZE_EQ(4, poly->geom.polygon.num_vertices, "4 vertices added");
  TEST_ASSERT(poly->is_aabb_dirty, "Adding vertex sets is_aabb_dirty");

  // Remove vertex at index 1 (v2) and verify full content shift
  TEST_ASSERT(polygon_remove_vertex(poly, 1), "Remove vertex index 1");
  TEST_ASSERT_SIZE_EQ(3, poly->geom.polygon.num_vertices, "3 vertices left");
  TEST_ASSERT_DOUBLE_NEAR(0.0, poly->geom.polygon.vertices[0].x, 0.001,
                          "Index 0 preserved (v1.x)");
  TEST_ASSERT_DOUBLE_NEAR(5.0, poly->geom.polygon.vertices[1].x, 0.001,
                          "Index 1 shifted correctly (v3.x)");
  TEST_ASSERT_DOUBLE_NEAR(10.0, poly->geom.polygon.vertices[1].y, 0.001,
                          "Index 1 shifted correctly (v3.y)");
  TEST_ASSERT_DOUBLE_NEAR(0.0, poly->geom.polygon.vertices[2].x, 0.001,
                          "Index 2 shifted correctly (v4.x)");
  TEST_ASSERT_DOUBLE_NEAR(5.0, poly->geom.polygon.vertices[2].y, 0.001,
                          "Index 2 shifted correctly (v4.y)");

  // Out of bounds removal
  TEST_ASSERT(!polygon_remove_vertex(poly, 10), "Out of bounds removal fails");

  // Stress test: dynamic resizing progression (4 -> 8 -> 16 -> ... -> 128)
  for (int i = 0; i < 100; i++) {
    Point pt = {(double)i, (double)i};
    polygon_add_vertex(poly_stress, pt);
    if (i == 4) {
      TEST_ASSERT_SIZE_EQ(8, poly_stress->geom.polygon.capacity,
                          "Add vertex number 5 doubles capacity to 8");
    } else if (i == 8) {
      TEST_ASSERT_SIZE_EQ(16, poly_stress->geom.polygon.capacity,
                          "Add vertex number 9 doubles capacity to 16");
    } else if (i == 99) {
      TEST_ASSERT_SIZE_EQ(128, poly_stress->geom.polygon.capacity,
                          "Add vertex number 100 capacity is 128");
    }
  }

  TEST_ASSERT(!polygon_remove_vertex(poly_stress, 100),
              "Out of bounds removal fails");

  TEST_ASSERT(polygon_remove_vertex(poly_stress, 99), "Remove vertex 99");

  TEST_ASSERT_SIZE_EQ(99, poly_stress->geom.polygon.num_vertices,
                      "Number of vertices is 99");

  TEST_ASSERT_SIZE_EQ(128, poly_stress->geom.polygon.capacity,
                      "Capacity remains 128");

  TEST_ASSERT(
      polygon_remove_vertex(poly_stress, 0),
      "Remove vertex at index 0 forcing shift of all remaining elements");

  TEST_ASSERT_SIZE_EQ(98, poly_stress->geom.polygon.num_vertices,
                      "Number of vertices is 98");
  TEST_ASSERT_DOUBLE_NEAR(1.0, poly_stress->geom.polygon.vertices[0].x, 0.001,
                          "New head at index 0 is old index 1");

  // Polygon becoming empty via removal
  polygon_add_vertex(poly_oneV, v1);
  TEST_ASSERT(polygon_remove_vertex(poly_oneV, 0),
              "Remove only vertex from a polygon");
  TEST_ASSERT_SIZE_EQ(0, poly_oneV->geom.polygon.num_vertices,
                      "Number of vertices is 0");
  TEST_ASSERT(!polygon_remove_vertex(poly_oneV, 0),
              "Removing from already empty polygon fails safely");

  primitive_destroy(poly);
  primitive_destroy(poly_stress);
  primitive_destroy(poly_oneV);
}

// ============================================================================
// PHASE 3 TESTS: GEOMETRY, AABB, TRANSFORMATIONS & CONTAINMENT
// ============================================================================

static void test_phase3_geometry_and_aabb(void) {
  printf("\n--- Running Phase 3 Tests: Geometry & Containment ---\n");

  Color green = {0, 255, 0};
  Point center = {50.0, 50.0};
  Point p1_segment = {10.0, 50.0};
  Point p2_segment = {30.0, 50.0};
  Point midpoint_segment = {20.0, 52.0};
  Point wrong_segment = {20.0, 52.1};
  Point top_left = {10.0, 10.0};

  Primitive *c = primitive_create_circle(1, center, 10.0, green, 1.0, 1);
  Primitive *segment =
      primitive_create_segment(2, p1_segment, p2_segment, green, 1.0, 1);
  Primitive *poly_empty = primitive_create_polygon(3, green, 1.0, 1);
  Primitive *poly_one = primitive_create_polygon(4, green, 1.0, 1);
  Primitive *rectangle =
      primitive_create_rectangle(5, top_left, 20.0, 5.0, green, 1.0, 1);

  // --- Circle AABB & Containment ---
  TEST_ASSERT_DOUBLE_NEAR(40.0, c->aabb.min.x, 0.001, "Circle AABB min.x");
  TEST_ASSERT_DOUBLE_NEAR(60.0, c->aabb.max.x, 0.001, "Circle AABB max.x");

  Point inside = {52.0, 52.0};
  Point outside = {100.0, 100.0};
  TEST_ASSERT(primitive_contains_point(c, inside), "Circle contains point");
  TEST_ASSERT(!primitive_contains_point(c, outside), "Circle outside point");

  // Translation of Circle
  primitive_translate(c, 10.0, -5.0);
  TEST_ASSERT(c->is_aabb_dirty, "Translate sets is_aabb_dirty");
  primitive_update_aabb(c);
  TEST_ASSERT(!c->is_aabb_dirty, "update_aabb clears is_aabb_dirty");
  TEST_ASSERT_DOUBLE_NEAR(60.0, c->geom.circle.center.x, 0.001,
                          "Translated center x");
  TEST_ASSERT_DOUBLE_NEAR(50.0, c->aabb.min.x, 0.001,
                          "Updated AABB after translate");

  // Scale of Circle around center
  primitive_scale(c, 2.0);
  TEST_ASSERT(c->is_aabb_dirty, "Scale sets is_aabb_dirty on circle");
  primitive_update_aabb(c);
  TEST_ASSERT_DOUBLE_NEAR(60.0, c->geom.circle.center.x, 0.001,
                          "Center remains unchanged on circle scale");
  TEST_ASSERT_DOUBLE_NEAR(20.0, c->geom.circle.radius, 0.001,
                          "Circle radius scaled by 2.0");
  TEST_ASSERT_DOUBLE_NEAR(40.0, c->aabb.min.x, 0.001,
                          "Scaled circle AABB min.x");

  // Scale invalid factor rejection
  primitive_scale(c, 0.0);
  TEST_ASSERT_DOUBLE_NEAR(
      20.0, c->geom.circle.radius, 0.001,
      "Scale rejects factor == 0.0 without changing radius");
  primitive_scale(c, -1.0);
  TEST_ASSERT_DOUBLE_NEAR(20.0, c->geom.circle.radius, 0.001,
                          "Scale rejects factor < 0.0 without changing radius");
  primitive_scale(c, NAN);
  TEST_ASSERT_DOUBLE_NEAR(
      20.0, c->geom.circle.radius, 0.001,
      "Scale rejects factor == NAN without changing radius");

  // --- Segment: Tolerance, Containment and Reversed Endpoints ---
  TEST_ASSERT_DOUBLE_NEAR(48.0, segment->aabb.min.y, 0.001,
                          "Segment Tolerance on min y");
  TEST_ASSERT_DOUBLE_NEAR(52.0, segment->aabb.max.y, 0.001,
                          "Segment Tolerance on max y");

  TEST_ASSERT(primitive_contains_point(segment, midpoint_segment),
              "Point inside segment tolerance returns true");
  TEST_ASSERT(!primitive_contains_point(segment, wrong_segment),
              "Point outside segment tolerance returns false");

  // Segment diagonal with reversed endpoints (p1.x > p2.x && p1.y > p2.y)
  Point rev_p1 = {50.0, 40.0}, rev_p2 = {10.0, 10.0};
  Primitive *seg_rev =
      primitive_create_segment(6, rev_p1, rev_p2, green, 1.0, 1);
  TEST_ASSERT_NOT_NULL(seg_rev, "Reversed segment allocated");
  if (seg_rev) {
    TEST_ASSERT_DOUBLE_NEAR(8.0, seg_rev->aabb.min.x, 0.001,
                            "Reversed segment AABB min.x includes tolerance");
    TEST_ASSERT_DOUBLE_NEAR(8.0, seg_rev->aabb.min.y, 0.001,
                            "Reversed segment AABB min.y includes tolerance");
    TEST_ASSERT_DOUBLE_NEAR(52.0, seg_rev->aabb.max.x, 0.001,
                            "Reversed segment AABB max.x includes tolerance");
    TEST_ASSERT_DOUBLE_NEAR(42.0, seg_rev->aabb.max.y, 0.001,
                            "Reversed segment AABB max.y includes tolerance");

    // Segment translation
    primitive_translate(seg_rev, 10.0, 5.0);
    primitive_update_aabb(seg_rev);
    TEST_ASSERT_DOUBLE_NEAR(60.0, seg_rev->geom.segment.p1.x, 0.001,
                            "Reversed segment p1.x translated");
    TEST_ASSERT_DOUBLE_NEAR(20.0, seg_rev->geom.segment.p2.x, 0.001,
                            "Reversed segment p2.x translated");

    // Segment scale around midpoint: P1:{60,45}, P2:{20,15} -> Midpoint:{40,30}
    primitive_scale(seg_rev, 2.0);
    primitive_update_aabb(seg_rev);
    TEST_ASSERT_DOUBLE_NEAR(80.0, seg_rev->geom.segment.p1.x, 0.001,
                            "Segment p1.x scaled around midpoint");
    TEST_ASSERT_DOUBLE_NEAR(0.0, seg_rev->geom.segment.p2.x, 0.001,
                            "Segment p2.x scaled around midpoint");
    primitive_destroy(seg_rev);
  }

  // --- Rectangle: Scaling, Containment and Boundary Limits ---
  primitive_scale(rectangle, 2.0);
  TEST_ASSERT_DOUBLE_NEAR(top_left.x, rectangle->geom.rectangle.top_left.x,
                          0.001, "Top left.x stays fixed on scale");
  TEST_ASSERT_DOUBLE_NEAR(top_left.y, rectangle->geom.rectangle.top_left.y,
                          0.001, "Top left.y stays fixed on scale");
  TEST_ASSERT_DOUBLE_NEAR(40.0, rectangle->geom.rectangle.width, 0.001,
                          "Width multiplied by 2.0");
  TEST_ASSERT_DOUBLE_NEAR(10.0, rectangle->geom.rectangle.height, 0.001,
                          "Height multiplied by 2.0");

  primitive_scale(rectangle, 0.5);
  TEST_ASSERT_DOUBLE_NEAR(20.0, rectangle->geom.rectangle.width, 0.001,
                          "Width scaled back to 20.0");
  TEST_ASSERT_DOUBLE_NEAR(5.0, rectangle->geom.rectangle.height, 0.001,
                          "Height scaled back to 5.0");

  // Inclusive borders on non-square rectangle (top_left: 10,10; W=20, H=5 ->
  // bounds [10,30]x[10,15])
  Point r_inside = {20.0, 12.0};
  Point r_top_edge = {20.0, 10.0};
  Point r_bottom_edge = {20.0, 15.0};
  Point r_left_edge = {10.0, 12.0};
  Point r_right_edge = {30.0, 12.0};
  Point r_out_x = {30.001, 12.0};
  Point r_out_y = {20.0, 15.001};
  TEST_ASSERT(primitive_contains_point(rectangle, r_inside),
              "Point inside rectangle");
  TEST_ASSERT(primitive_contains_point(rectangle, r_top_edge),
              "Point on top border");
  TEST_ASSERT(primitive_contains_point(rectangle, r_bottom_edge),
              "Point on bottom border");
  TEST_ASSERT(primitive_contains_point(rectangle, r_left_edge),
              "Point on left border");
  TEST_ASSERT(primitive_contains_point(rectangle, r_right_edge),
              "Point on right border");
  TEST_ASSERT(!primitive_contains_point(rectangle, r_out_x),
              "Point outside rectangle X");
  TEST_ASSERT(!primitive_contains_point(rectangle, r_out_y),
              "Point outside rectangle Y");

  // --- Polygon: Empty, Single Vertex, Inverted Box and Concave Geometry ---
  primitive_update_aabb(poly_empty);
  TEST_ASSERT_DOUBLE_NEAR(0.0, poly_empty->aabb.min.x, 0.001,
                          "Empty poly min.x is 0 (inverted box)");
  TEST_ASSERT_DOUBLE_NEAR(-1.0, poly_empty->aabb.max.x, 0.001,
                          "Empty poly max.x is -1 (inverted box)");

  Point p_single = {50.0, 50.0};
  polygon_add_vertex(poly_one, p_single);
  Point click_pt = {50.0, 50.0};
  TEST_ASSERT(!primitive_contains_point(poly_empty, click_pt),
              "Empty poly cannot contain points");
  TEST_ASSERT(!primitive_contains_point(poly_one, click_pt),
              "1-vertex poly cannot contain points");

  // Concave 'L' polygon: (0,0) -> (30,0) -> (30,10) -> (10,10) -> (10,30) ->
  // (0,30)
  Primitive *poly_concave = primitive_create_polygon(7, green, 1.0, 1);
  TEST_ASSERT_NOT_NULL(poly_concave, "Concave polygon allocated");
  if (poly_concave) {
    Point l_pts[] = {{0.0, 0.0},   {30.0, 0.0},  {30.0, 10.0},
                     {10.0, 10.0}, {10.0, 30.0}, {0.0, 30.0}};
    for (size_t i = 0; i < 6; i++) {
      polygon_add_vertex(poly_concave, l_pts[i]);
    }

    primitive_update_aabb(poly_concave);
    TEST_ASSERT_DOUBLE_NEAR(0.0, poly_concave->aabb.min.x, 0.001,
                            "L-poly AABB min.x");
    TEST_ASSERT_DOUBLE_NEAR(30.0, poly_concave->aabb.max.x, 0.001,
                            "L-poly AABB max.x");

    Point pt_base = {5.0, 5.0};     // Inside
    Point pt_arm = {5.0, 20.0};     // Inside
    Point pt_cavity = {20.0, 20.0}; // In AABB, but OUTSIDE concave polygon
    Point pt_out = {40.0, 40.0};    // Outside AABB

    TEST_ASSERT(primitive_contains_point(poly_concave, pt_base),
                "Point inside concave poly base");
    TEST_ASSERT(primitive_contains_point(poly_concave, pt_arm),
                "Point inside concave poly arm");
    TEST_ASSERT(!primitive_contains_point(poly_concave, pt_cavity),
                "Point inside AABB cavity of concave poly returns false");
    TEST_ASSERT(!primitive_contains_point(poly_concave, pt_out),
                "Point strictly outside concave poly returns false");

    // Translation of polygon
    primitive_translate(poly_concave, 10.0, 10.0);
    primitive_update_aabb(poly_concave);
    TEST_ASSERT_DOUBLE_NEAR(10.0, poly_concave->aabb.min.x, 0.001,
                            "Translated polygon AABB min.x");
    TEST_ASSERT_DOUBLE_NEAR(40.0, poly_concave->aabb.max.x, 0.001,
                            "Translated polygon AABB max.x");

    primitive_destroy(poly_concave);
  }

  primitive_destroy(rectangle);
  primitive_destroy(poly_empty);
  primitive_destroy(poly_one);
  primitive_destroy(segment);
  primitive_destroy(c);
}

// ============================================================================
// PHASE 4 TESTS: VECTOR SCENE COLLECTION MANAGEMENT
// ============================================================================

static void test_phase4_scene_collection(void) {
  printf("\n--- Running Phase 4 Tests: VectorScene Collection ---\n");

  Color bg = {255, 255, 255};
  VectorScene *scene = vector_scene_create(800, 600, bg);
  TEST_ASSERT_NOT_NULL(scene, "Scene creation");
  TEST_ASSERT_INT_EQ(800, vector_scene_get_width(scene), "Scene width");

  Color red = {255, 0, 0};
  Point center = {100.0, 100.0};
  Primitive *c1 = primitive_create_circle(-1, center, 20.0, red, 1.0, 5);

  int id1 = vector_scene_add_primitive(scene, c1);
  TEST_ASSERT(id1 >= 0, "Scene Add Primitive auto-assigns valid ID");
  TEST_ASSERT_SIZE_EQ(1, vector_scene_get_count(scene), "Scene count == 1");

  Primitive *found = vector_scene_get_primitive_by_id(scene, id1);
  TEST_ASSERT_NOT_NULL(found, "Find primitive by ID");

  TEST_ASSERT(vector_scene_remove_primitive(scene, id1),
              "Remove primitive by ID");
  TEST_ASSERT_SIZE_EQ(0, vector_scene_get_count(scene), "Scene count == 0");

  // --- Complementary Phase 4 tests ---
  TEST_ASSERT_NULL(vector_scene_create(0, 100, bg), "Scene rejects width == 0");
  TEST_ASSERT_NULL(vector_scene_create(100, -5, bg),
                   "Scene rejects negative height");
  vector_scene_destroy(NULL); // NULL-safe check

  VectorScene *s4 = vector_scene_create(800, 600, bg);
  TEST_ASSERT_NOT_NULL(s4, "Scene s4 created");

  // ID policy: auto ID (-1) must not collide with existing manual ID 0
  Primitive *manual0 = primitive_create_circle(0, center, 10.0, red, 1.0, 1);
  Primitive *auto_p = primitive_create_circle(-1, center, 15.0, red, 1.0, 2);
  int id_m = vector_scene_add_primitive(s4, manual0);
  int id_a = vector_scene_add_primitive(s4, auto_p);
  TEST_ASSERT_INT_EQ(0, id_m, "Manual ID 0 preserved");
  TEST_ASSERT(id_a > 0, "Auto ID skips collision with manual ID 0");

  // Translate and set_z_index (valid and nonexistent IDs)
  TEST_ASSERT(vector_scene_translate_primitive(s4, id_m, 25.0, -10.0),
              "Translate primitive by ID succeeds");
  BoundingBox moved_box =
      primitive_get_aabb(vector_scene_get_primitive_by_id(s4, id_m));
  TEST_ASSERT_DOUBLE_NEAR(115.0, moved_box.min.x, 0.001,
                          "Translated primitive AABB min.x updated");
  TEST_ASSERT(!vector_scene_translate_primitive(s4, 99999, 1.0, 1.0),
              "Translate nonexistent ID fails");

  TEST_ASSERT(vector_scene_set_z_index(s4, id_m, 50), "Set z_index succeeds");
  TEST_ASSERT_INT_EQ(
      50, primitive_get_z_index(vector_scene_get_primitive_by_id(s4, id_m)),
      "Updated z_index matches");
  TEST_ASSERT(!vector_scene_set_z_index(s4, 99999, 10),
              "Set z_index nonexistent ID fails");

  // Dynamic expansion to 1000 primitives + removals (head, middle, tail)
  bool stress_ok = true;
  for (int i = 0; i < 1000; i++) {
    Primitive *extra =
        primitive_create_circle(-1, (Point){(double)i, 50.0}, 5.0, red, 1.0, i);
    if (vector_scene_add_primitive(s4, extra) < 0) {
      primitive_destroy(extra);
      stress_ok = false;
      break;
    }
  }
  TEST_ASSERT(stress_ok, "Add 1000 stress primitives succeeds");
  TEST_ASSERT_SIZE_EQ(1002, vector_scene_get_count(s4),
                      "Scene holds 1002 primitives");

  int first_id = primitive_get_id(vector_scene_get_primitive_by_index(s4, 0));
  int mid_id = primitive_get_id(vector_scene_get_primitive_by_index(s4, 500));
  int last_id = primitive_get_id(vector_scene_get_primitive_by_index(s4, 1001));
  TEST_ASSERT(vector_scene_remove_primitive(s4, first_id), "Remove first");
  TEST_ASSERT(vector_scene_remove_primitive(s4, mid_id), "Remove middle");
  TEST_ASSERT(vector_scene_remove_primitive(s4, last_id), "Remove last");
  TEST_ASSERT_SIZE_EQ(999, vector_scene_get_count(s4),
                      "Count == 999 after 3 removals");

  // Save & load (.vsc) round-trip
  TEST_ASSERT(vector_scene_save_text(s4, "test_scene_io.vsc"),
              "Save scene text succeeds");
  VectorScene *loaded = vector_scene_load_text("test_scene_io.vsc");
  TEST_ASSERT_NOT_NULL(loaded, "Load scene text succeeds");
  if (loaded) {
    TEST_ASSERT_SIZE_EQ(999, vector_scene_get_count(loaded),
                        "Loaded scene count matches");
    vector_scene_destroy(loaded);
  }
  remove("test_scene_io.vsc");
  vector_scene_destroy(s4);

  vector_scene_destroy(scene);
}

// ============================================================================
// PHASE 5 TESTS: SORTING, PICKING & RENDER
// ============================================================================

static void test_phase5_sorting_picking_render(void) {
  printf("\n--- Running Phase 5 Tests: Sorting, Picking & Render ---\n");

  Color bg = {255, 255, 255};
  VectorScene *scene = vector_scene_create(200, 200, bg);

  Color c1_color = {255, 0, 0};
  Color c2_color = {0, 255, 0};
  Point center = {100.0, 100.0};

  Primitive *p1 = primitive_create_circle(1, center, 40.0, c1_color, 1.0, 10);
  Primitive *p2 = primitive_create_circle(2, center, 20.0, c2_color, 1.0, 20);

  vector_scene_add_primitive(scene, p1);
  vector_scene_add_primitive(scene, p2);

  // Pick top primitive
  PickStats pick_stats = {0, 0};
  Point test_pt = {100.0, 100.0};
  Primitive *top =
      vector_scene_pick_top_primitive(scene, test_pt, true, &pick_stats);
  TEST_ASSERT_NOT_NULL(top, "Top primitive found");
  if (top) {
    TEST_ASSERT_INT_EQ(2, top->id, "Top primitive ID match (z_index 20)");
  }
  TEST_ASSERT(pick_stats.aabb_tests > 0, "AABB tests counted");

  // Sort Test
  SortStats sort_stats = {0, 0};
  vector_scene_sort_by_z(scene, true, &sort_stats);
  TEST_ASSERT(sort_stats.comparisons > 0, "Sort comparisons counted");

  // Render Test
  TEST_ASSERT(vector_scene_render(scene, "test_render.ppm"),
              "Render output file");

  // --- Complementary Phase 5 tests (edge cases, stability, unsorted) ---
  VectorScene *empty_s = vector_scene_create(100, 100, bg);
  SortStats ss_empty = {99, 99};
  vector_scene_sort_by_z(empty_s, true, &ss_empty);
  TEST_ASSERT(ss_empty.comparisons == 0 && ss_empty.swaps == 0,
              "Sort on empty scene resets stats to 0");
  vector_scene_sort_by_z(empty_s, false, NULL); // stats == NULL safe

  PickStats ps_empty = {99, 99};
  TEST_ASSERT_NULL(vector_scene_pick_top_primitive(empty_s, (Point){10, 10},
                                                   true, &ps_empty),
                   "Pick on empty scene returns NULL");
  TEST_ASSERT(ps_empty.aabb_tests == 0 && ps_empty.exact_tests == 0,
              "Pick on empty scene resets stats to 0");
  TEST_ASSERT_NULL(
      vector_scene_pick_top_primitive(empty_s, (Point){10, 10}, false, NULL),
      "Pick with stats == NULL on empty scene safe");
  TEST_ASSERT(vector_scene_render(empty_s, "test_empty_render.ppm"),
              "Render empty scene succeeds");
  remove("test_empty_render.ppm");
  vector_scene_destroy(empty_s);

  // Picking on unsorted scene (opt vs direct, NULL stats) and after set_z_index
  VectorScene *s5 = vector_scene_create(300, 300, bg);
  Primitive *z10 =
      primitive_create_circle(1, (Point){100, 100}, 40, c1_color, 1.0, 10);
  Primitive *z30 =
      primitive_create_circle(2, (Point){100, 100}, 40, c2_color, 1.0, 30);
  Primitive *z20 =
      primitive_create_circle(3, (Point){100, 100}, 40, c1_color, 0.5, 20);
  Primitive *off = primitive_create_rectangle(4, (Point){-500, -500}, 20, 20,
                                              c1_color, 1.0, 40);
  Primitive *invis =
      primitive_create_circle(5, (Point){100, 100}, 40, c1_color, 0.0, 50);

  vector_scene_add_primitive(s5, z10);
  vector_scene_add_primitive(s5, z30);
  vector_scene_add_primitive(s5, z20);
  vector_scene_add_primitive(s5, off);

  // Scene is unsorted: [z=10, z=30, z=20, off(z=40)]
  Primitive *pick_opt =
      vector_scene_pick_top_primitive(s5, (Point){100, 100}, true, NULL);
  Primitive *pick_dir =
      vector_scene_pick_top_primitive(s5, (Point){100, 100}, false, NULL);
  TEST_ASSERT_INT_EQ(2, primitive_get_id(pick_opt),
                     "Opt pick on unsorted scene returns highest z (30)");
  TEST_ASSERT_INT_EQ(2, primitive_get_id(pick_dir),
                     "Direct pick on unsorted scene returns highest z (30)");

  // Render must not mutate the internal order of the const scene
  TEST_ASSERT(vector_scene_render(s5, "test_const_render.ppm"),
              "Render unsorted scene with off-canvas primitive succeeds");
  TEST_ASSERT_INT_EQ(
      1, primitive_get_id(vector_scene_get_primitive_by_index(s5, 0)),
      "Render preserves original order (index 0 still ID 1)");
  TEST_ASSERT_INT_EQ(
      2, primitive_get_id(vector_scene_get_primitive_by_index(s5, 1)),
      "Render preserves original order (index 1 still ID 2)");
  remove("test_const_render.ppm");

  // Update z_index and test picking again without sorting
  vector_scene_set_z_index(s5, 1, 100);
  Primitive *after_z =
      vector_scene_pick_top_primitive(s5, (Point){100, 100}, true, NULL);
  TEST_ASSERT_INT_EQ(1, primitive_get_id(after_z),
                     "Pick reflects set_z_index without requiring sort");

  // Insertion Sort (use_fast_sort == false) + tie-breaking stability
  vector_scene_add_primitive(s5, invis); // z=50
  vector_scene_set_z_index(s5, 1,
                           20); // two primitives now share z=20 (ID 1 and ID 3)
  SortStats ins_stats = {0, 0};
  vector_scene_sort_by_z(s5, false, &ins_stats);
  TEST_ASSERT(ins_stats.comparisons > 0, "Insertion sort counted comparisons");
  // Expected order: ID 1 (z=20), ID 3 (z=20), ID 2 (z=30), ID 4 (z=40), ID 5
  // (z=50)
  TEST_ASSERT_INT_EQ(
      1, primitive_get_id(vector_scene_get_primitive_by_index(s5, 0)),
      "Insertion sort stable: ID 1 before ID 3");
  TEST_ASSERT_INT_EQ(
      3, primitive_get_id(vector_scene_get_primitive_by_index(s5, 1)),
      "Insertion sort stable: ID 3 second");
  TEST_ASSERT_INT_EQ(
      5, primitive_get_id(vector_scene_get_primitive_by_index(s5, 4)),
      "Insertion sort max z last");

  vector_scene_destroy(s5);

  vector_scene_destroy(scene);
}

// ============================================================================
// MAIN TEST RUNNER
// ============================================================================

int main(int argc, char **argv) {
  int phase = 0;
  if (argc > 1) {
    phase = atoi(argv[1]);
  }

  printf("=========================================================\n");
  printf("  AED 2026/2027 — UNIT TEST SUITE (C STYLE GUIDE COMPLIANT)\n");
  printf("=========================================================\n");

  if (phase == 0 || phase == 1) {
    test_phase1_primitive_constructors();
  }
  if (phase == 0 || phase == 2) {
    test_phase2_polygon_manipulation();
  }
  if (phase == 0 || phase == 3) {
    test_phase3_geometry_and_aabb();
  }
  if (phase == 0 || phase == 4) {
    test_phase4_scene_collection();
  }
  if (phase == 0 || phase == 5) {
    test_phase5_sorting_picking_render();
  }

  printf("\n=========================================================\n");
  printf("  TEST RESULTS: %d/%d Passed (%d Failed)\n", g_tests_passed,
         g_tests_run, g_tests_failed);
  printf("=========================================================\n");

  return (g_tests_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
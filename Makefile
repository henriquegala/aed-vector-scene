# ============================================================================
# Makefile for AED 2026/2027 1st Project: VectorScene ADT
# ============================================================================

CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c17 -g -O2
LDFLAGS = -lm

# Test suite target
TEST_SRC = unit_tests.c primitive.c vector_scene.c
TEST_OBJ = $(TEST_SRC:.c=.o)
TEST_TARGET = unit_tests

# Demo application target
DEMO_SRC = demo_app.c primitive.c vector_scene.c
DEMO_OBJ = $(DEMO_SRC:.c=.o)
DEMO_TARGET = demo_app

# Benchmark application target
BENCH_SRC = bench.c primitive.c vector_scene.c
BENCH_OBJ = $(BENCH_SRC:.c=.o)
BENCH_TARGET = bench

# Render VSC application target
RENDER_SRC = render_vsc.c primitive.c vector_scene.c
RENDER_OBJ = $(RENDER_SRC:.c=.o)
RENDER_TARGET = render_vsc

# Artistic composition files
ART_VSC = art_group_131898_132163.vsc
ART_PPM = art_group_131898_132163.ppm

all: $(TEST_TARGET)$(DEMO_TARGET) $(BENCH_TARGET)$(RENDER_TARGET)

$(TEST_TARGET): $(TEST_OBJ)$(CC) $(CFLAGS) -o$@ $^$(LDFLAGS)

$(DEMO_TARGET): $(DEMO_OBJ)$(CC) $(CFLAGS) -o$@ $^$(LDFLAGS)

$(BENCH_TARGET):$(BENCH_OBJ)
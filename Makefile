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

all: $(TEST_TARGET) $(DEMO_TARGET) $(BENCH_TARGET) $(RENDER_TARGET)

$(TEST_TARGET): $(TEST_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(DEMO_TARGET): $(DEMO_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BENCH_TARGET): $(BENCH_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(RENDER_TARGET): $(RENDER_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: $(TEST_TARGET)
	./$(TEST_TARGET)

test-fase1: $(TEST_TARGET)
	./$(TEST_TARGET) 1

test-fase2: $(TEST_TARGET)
	./$(TEST_TARGET) 2

test-fase3: $(TEST_TARGET)
	./$(TEST_TARGET) 3

test-fase4: $(TEST_TARGET)
	./$(TEST_TARGET) 4

test-fase5: $(TEST_TARGET)
	./$(TEST_TARGET) 5

demo: $(DEMO_TARGET)
	./$(DEMO_TARGET)

run-bench: $(BENCH_TARGET)
	./$(BENCH_TARGET)

render: $(RENDER_TARGET)
	./$(RENDER_TARGET) $(ART_VSC) $(ART_PPM)

memcheck: $(TEST_TARGET)
	valgrind --leak-check=full --show-leak-kinds=all ./$(TEST_TARGET)

clean:
	rm -f *.o $(TEST_TARGET) $(DEMO_TARGET) $(BENCH_TARGET) $(RENDER_TARGET) test_render.ppm created_scene.vsc created_scene.ppm modified_scene.vsc modified_scene.ppm picking_results.csv $(ART_PPM)

.PHONY: all test test-fase1 test-fase2 test-fase3 test-fase4 test-fase5 demo run-bench render memcheck clean
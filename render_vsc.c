#include <stdio.h>
#include "vector_scene.h"

int main(int argc, char **argv) {
  if (argc != 3) {
    printf("Uso: %s <entrada.vsc> <saida.ppm>\n", argv[0]);
    return 1;
  }
  VectorScene *s = vector_scene_load_text(argv[1]);
  if (!s) return 1;
  bool ok = vector_scene_render(s, argv[2]);
  vector_scene_destroy(s);
  return ok ? 0 : 1;
}
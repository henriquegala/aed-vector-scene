/**
 * @file render_vsc.c
 * @brief CLI Utility for Rendering Vector Scene (.vsc) Files to PPM Images
 *
 * Algoritmos e Estruturas de Dados 2026/2027
 * Departamento de Electrónica, Telecomunicações e Informática - UA
 *
 * @details
 *
 * 1. Text-to-Raster Pipeline:
 *    Deserializes a scene from a `.vsc` text specification via
 *    `vector_scene_load_text`, rasterizes all primitives into a binary P6 PPM
 *    file via `vector_scene_render`, and guarantees full heap cleanup on both
 *    success and error paths.
 */

/**
 * STUDENT NAME: Henrique Gala
 * STUDENT NUMBER: 131898
 * STUDENT NAME: Tomás Marques
 * STUDENT NUMBER: 132163
 */

#include "vector_scene.h"
#include <stdio.h>

// ============================================================================
// ENTRY POINT
// ============================================================================

/**
 * @brief Validates CLI arguments (<input.vsc> <output.ppm>), loads the vector
 * scene from disk, renders it to the target PPM path, and releases all scene
 * resources before returning the exit status.
 */
int main(int argc, char **argv) {
  if (argc != 3) {
    printf("Uso: %s <entrada.vsc> <saida.ppm>\n", argv[0]);
    return 1;
  }
  VectorScene *s = vector_scene_load_text(argv[1]);
  if (!s)
    return 1;
  bool ok = vector_scene_render(s, argv[2]);
  vector_scene_destroy(s);
  return ok ? 0 : 1;
}
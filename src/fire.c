#include "fire.h"
#include <omp.h>
#include <stdlib.h>
#include <time.h>


// Simple thread-safe random number generator helper
// A simple LCG (Linear Congruential Generator)
unsigned int my_rand(unsigned int *seed) {
  *seed = (*seed * 1103515245 + 12345) & 0x7fffffff;
  return *seed;
}

void update_grid(Grid *current, Grid *next, FireConfig config) {
  int w = current->global_width;
  int h_local = current->local_height;

#pragma omp parallel
  {
    // Thread-private seed based on thread ID and time
    unsigned int seed = (unsigned int)(omp_get_thread_num() + time(NULL));

#pragma omp for collapse(2)
    for (int y = 1; y <= h_local; y++) {
      for (int x = 0; x < w; x++) {
        double state = current->data[IDX(current, y, x)];
        double next_state = state;

        if (state == CELL_BURNING) {
          // Burning cell turns into Burnt
          next_state = CELL_BURNT;
        } else if (state == CELL_BURNT) {
          // Burnt stays burnt
          next_state = CELL_BURNT;
        } else if (state > CELL_EMPTY) {
          // It is a tree (fuel > 0)
          // Check neighbors
          int burning_neighbors = 0;

          // 8-neighbor stencil (Moore neighborhood)
          for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
              if (dy == 0 && dx == 0)
                continue;

              int ny = y + dy;
              int nx = x + dx;

              // Check boundary within the allocated strip
              // (Ghosts are valid access at y=0 and y=h_local+1)
              // But we also need to check global X boundaries
              if (nx >= 0 && nx < w) {
                if (current->data[IDX(current, ny, nx)] == CELL_BURNING) {
                  burning_neighbors++;
                }
              }
            }
          }

          if (burning_neighbors > 0) {
            // Probability calculation
            // P = density * (base + intensity * neighbors)
            // This is a heuristic model
            // state is 1.0 (full fuel), could be less if we modeled partial
            // burn But let's stick to simple state transition to Burning

            double p =
                config.density * (config.probability_base +
                                  config.intensity * burning_neighbors * 0.1);

            // Clamp probability
            if (p > 1.0)
              p = 1.0;

            double r = (double)my_rand(&seed) / (double)0x7fffffff;

            if (r < p) {
              next_state = CELL_BURNING;
            }
          }
        }

        next->data[IDX(next, y, x)] = next_state;
      }
    }
  }
}

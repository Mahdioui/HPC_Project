#include <stdio.h>
#include <time.h>
#include "grid.h"

Grid* create_grid(int global_width, int global_height, int local_height, int start_row) {
    Grid *g = (Grid*) malloc(sizeof(Grid));
    g->global_width = global_width;
    g->global_height = global_height;
    g->local_height = local_height;
    g->start_row = start_row;
    
    // Allocate data: width * (local_height + 2 ghosts)
    // +2 for top ghost row and bottom ghost row
    int total_rows = local_height + 2;
    g->data = (double*) calloc(total_rows * global_width, sizeof(double));
    
    if (g->data == NULL) {
        fprintf(stderr, "Failed to allocate grid memory\n");
        exit(1);
    }
    
    return g;
}

void free_grid(Grid *g) {
    if (g) {
        if (g->data) free(g->data);
        free(g);
    }
}

void init_forest(Grid *g, double density, int ignition_x, int ignition_y) {
    int w = g->global_width;
    int h_local = g->local_height;
    int start_y = g->start_row;
    
    // Seed random number generator (simple seeding)
    srand(time(NULL) + start_y);

    // Iterate over LOCAL real rows (1 to h_local inclusive in the data array)
    // Row 0 is top ghost, Row h_local+1 is bottom ghost
    for (int y = 1; y <= h_local; y++) {
        int global_y = start_y + (y - 1);
        for (int x = 0; x < w; x++) {
            double r = (double)rand() / RAND_MAX;
            if (r < density) {
                // Set as tree with density value
                // For simplicity, we can interpret 'density' as the initial health or fuel
                // But the requirement says "Forest density [0.0 -> 1.0]"
                // Let's store the density value itself as the state > 0
                g->data[IDX(g, y, x)] = 1.0; // Full health tree
            } else {
                g->data[IDX(g, y, x)] = CELL_EMPTY;
            }
            
            // Ignition
            if (global_y == ignition_y && x == ignition_x) {
                g->data[IDX(g, y, x)] = CELL_BURNING;
            }
        }
    }
}

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <mpi.h>
#include "grid.h"
#include "fire.h"
#include "mpi_utils.h"

// Configuration storage
typedef struct {
    int width;
    int height;
    double density;
    double intensity;
    double probability_base;
    int ignition_x;
    int ignition_y;
    int steps;
} Config;

void load_config(const char *filename, Config *cfg) {
    FILE *f = fopen(filename, "r");
    if (!f) {
        fprintf(stderr, "Error opening config file %s\n", filename);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }
    
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || strlen(line) < 3) continue;
        
        char key[50];
        double val;
        // Try parsing int/double mixed
        if (sscanf(line, "%[^=]=%lf", key, &val) == 2) {
            if (strcmp(key, "WIDTH") == 0) cfg->width = (int)val;
            else if (strcmp(key, "HEIGHT") == 0) cfg->height = (int)val;
            else if (strcmp(key, "DENSITY") == 0) cfg->density = val;
            else if (strcmp(key, "INTENSITY") == 0) cfg->intensity = val;
            else if (strcmp(key, "PROBABILITY_BASE") == 0) cfg->probability_base = val;
            else if (strcmp(key, "IGNITION_X") == 0) cfg->ignition_x = (int)val;
            else if (strcmp(key, "IGNITION_Y") == 0) cfg->ignition_y = (int)val;
            else if (strcmp(key, "STEPS") == 0) cfg->steps = (int)val;
        }
    }
    fclose(f);
}

int main(int argc, char **argv) {
    int rank, size;
    
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    // Load Configuration
    Config cfg;
    // Defaults
    cfg.width = 200; cfg.height = 200;
    cfg.density = 0.7; cfg.intensity = 0.5;
    cfg.ignition_x = 100; cfg.ignition_y = 100;
    cfg.steps = 100;
    
    if (argc > 1) {
        load_config(argv[1], &cfg);
    } else {
        if (rank == 0) printf("Usage: %s <config_file>\nUsing defaults...\n", argv[0]);
    }
    
    // Setup Domain decomposition
    int local_height, start_row;
    setup_mpi(&rank, &size, cfg.height, &local_height, &start_row);
    
    // Create Grids (Double Buffering)
    Grid *current = create_grid(cfg.width, cfg.height, local_height, start_row);
    Grid *next = create_grid(cfg.width, cfg.height, local_height, start_row);
    
    // Initialize Forest
    init_forest(current, cfg.density, cfg.ignition_x, cfg.ignition_y);
    // Copy initial state to next just in case
    // Though update_grid overwrites next completely usually, it's safer
    
    // Fire Config
    FireConfig fire_cfg;
    fire_cfg.density = cfg.density; // Base density multiplier
    fire_cfg.intensity = cfg.intensity;
    fire_cfg.probability_base = cfg.probability_base;
    
    // Synchronize
    MPI_Barrier(MPI_COMM_WORLD);
    double start_time = MPI_Wtime();
    
    // Initial Output
    gather_and_save(current, 0, rank, size, cfg.width, cfg.height);
    
    // Simulation Loop
    for (int step = 1; step <= cfg.steps; step++) {
        // Exchange Ghosts
        exchange_halos(current, rank, size);
        
        // Update Grid
        update_grid(current, next, fire_cfg);
        
        // Output (Frequency can be adjusted, doing at every step for animation)
        gather_and_save(next, step, rank, size, cfg.width, cfg.height);
        
        // Swap Pointers
        Grid *temp = current;
        current = next;
        next = temp;
    }
    
    double end_time = MPI_Wtime();
    
    if (rank == 0) {
        printf("Simulation completed in %f seconds.\n", end_time - start_time);
        printf("Grid: %dx%d, Steps: %d, Processes: %d\n", cfg.width, cfg.height, cfg.steps, size);
    }
    
    // Cleanup
    free_grid(current);
    free_grid(next);
    
    MPI_Finalize();
    return 0;
}

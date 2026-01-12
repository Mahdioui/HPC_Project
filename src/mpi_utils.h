#ifndef MPI_UTILS_H
#define MPI_UTILS_H

#include <mpi.h>
#include "grid.h"

// Initialize MPI and determine domain decomposition
void setup_mpi(int *rank, int *size, int global_height, int *local_height, int *start_row);

// Exchange halo rows (ghost cells) with neighbors
void exchange_halos(Grid *g, int rank, int size);

// Gather all local grids to rank 0 and write to file
void gather_and_save(Grid *g, int step, int rank, int size, int global_width, int global_height);

#endif

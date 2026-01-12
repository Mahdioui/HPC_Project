#include <stdio.h>
#include <string.h>
#include "mpi_utils.h"

void setup_mpi(int *rank, int *size, int global_height, int *local_height, int *start_row) {
    MPI_Comm_rank(MPI_COMM_WORLD, rank);
    MPI_Comm_size(MPI_COMM_WORLD, size);
    
    // Domain decomposition
    int base_height = global_height / *size;
    int remainder = global_height % *size;
    
    if (*rank < remainder) {
        *local_height = base_height + 1;
        *start_row = *rank * (*local_height);
    } else {
        *local_height = base_height;
        *start_row = *rank * base_height + remainder;
    }
}

void exchange_halos(Grid *g, int rank, int size) {
    int w = g->global_width;
    int h = g->local_height;
    
    // Neighbors
    int up_neighbor = (rank == 0) ? MPI_PROC_NULL : rank - 1;
    int down_neighbor = (rank == size - 1) ? MPI_PROC_NULL : rank + 1;
    
    MPI_Request reqs[4];
    MPI_Status stats[4];
    
    // Non-blocking receives
    // We initiate the receive operation immediately. 
    // This allows the MPI library to handle the incoming data in the background 
    // while the CPU could theoretically perform other useful work (Latency Hiding).
    // In a more advanced version, we would update the 'inner' grid here before waiting.
    MPI_Irecv(&g->data[IDX(g, h + 1, 0)], w, MPI_DOUBLE, down_neighbor, 0, MPI_COMM_WORLD, &reqs[0]);
    MPI_Irecv(&g->data[IDX(g, 0, 0)], w, MPI_DOUBLE, up_neighbor, 1, MPI_COMM_WORLD, &reqs[1]);
    
    // Non-blocking sends
    // Ideally, we start sending as soon as possible so the data is on the wire.
    MPI_Isend(&g->data[IDX(g, 1, 0)], w, MPI_DOUBLE, up_neighbor, 0, MPI_COMM_WORLD, &reqs[2]);
    MPI_Isend(&g->data[IDX(g, h, 0)], w, MPI_DOUBLE, down_neighbor, 1, MPI_COMM_WORLD, &reqs[3]);
    
    // Wait for all
    // This synchronization point ensures all halo data is present before the next comparison step.
    MPI_Waitall(4, reqs, stats);
}

// New function signature for Parallel I/O
// HPC OPTIMIZATION: MPI Parallel I/O
// Instead of gathering all data to Rank 0 (which serializes I/O and bottlesnecks memory),
// each Ranks writes its own portion of the grid directly to the file at the correct offset.
void save_grid_parallel(Grid *g, int step, int rank, int size, int global_width, int global_height) {
    (void)size; // Unused
    char filename[256];
    sprintf(filename, "output_step_%03d.bin", step);
    
    MPI_File fh;
    // MPI_MODE_CREATE | MPI_MODE_WRONLY: Open file for writing, create if not exists
    if (MPI_File_open(MPI_COMM_WORLD, filename, MPI_MODE_CREATE | MPI_MODE_WRONLY, MPI_INFO_NULL, &fh) != MPI_SUCCESS) {
        if (rank == 0) fprintf(stderr, "Error opening file %s\n", filename);
        return;
    }
    
    // Calculate global file offset
    // Each rank owns 'local_height' rows. The starting position in the file is determined by
    // the global 'start_row' index.
    MPI_Offset offset = (MPI_Offset)g->start_row * global_width * sizeof(double);
    
    // Data to write: Local real rows (exclude ghosts)
    // Pointer to first real row: &g->data[IDX(g, 1, 0)]
    // Count: local_height * global_width
    int count = g->local_height * global_width;
    
    MPI_Status status;
    MPI_File_write_at_all(fh, offset, &g->data[IDX(g, 1, 0)], count, MPI_DOUBLE, &status);
    
    MPI_File_close(&fh);
}

// Wrapper for backward compatibility or simple call
void gather_and_save(Grid *g, int step, int rank, int size, int global_width, int global_height) {
    save_grid_parallel(g, step, rank, size, global_width, global_height);
}

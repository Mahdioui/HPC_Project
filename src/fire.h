#ifndef FIRE_H
#define FIRE_H

#include "grid.h"

typedef struct {
    double density;
    double intensity;
    double probability_base;
} FireConfig;

// Core update function
// Updates 'next' grid based on 'current' grid state
void update_grid(Grid *current, Grid *next, FireConfig config);

#endif

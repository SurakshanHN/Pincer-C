#ifndef STORAGE_H
#define STORAGE_H

#include "graph.h"

/* Purpose: Load packages and dependencies from a text file into the graph. Time complexity: O(V * E) */
int storage_load(Graph *g, const char *filepath);

/* Purpose: Save all packages and dependencies from the graph to a text file. Time complexity: O(V + E) */
int storage_save(const Graph *g, const char *filepath);

#endif /* STORAGE_H */

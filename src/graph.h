#ifndef GRAPH_H
#define GRAPH_H

#define MAX_PACKAGES 100
#define MAX_NAME_LEN 64
#define MAX_VER_LEN  32

typedef enum {
    COLOR_WHITE = 0,
    COLOR_GRAY  = 1,
    COLOR_BLACK = 2
} NodeColor;

typedef enum {
    GRAPH_OK = 0,
    GRAPH_ERR_FULL,
    GRAPH_ERR_DUPLICATE,
    GRAPH_ERR_NOT_FOUND,
    GRAPH_ERR_SELF_DEP,
    GRAPH_ERR_DUP_EDGE,
    GRAPH_ERR_CYCLE,
    GRAPH_ERR_INSTALLED,
    GRAPH_ERR_HAS_DEPENDENTS,
    GRAPH_ERR_INVALID,
    GRAPH_ERR_MEMORY
} GraphResult;

typedef struct DepEdge {
    int target;
    struct DepEdge *next;
} DepEdge;

typedef struct Package {
    char name[MAX_NAME_LEN];
    char version[MAX_VER_LEN];
    int installed;
    DepEdge *deps;
} Package;

typedef struct Graph {
    Package nodes[MAX_PACKAGES];
    int count;
} Graph;

/* Purpose: Initialize an empty package graph. Time complexity: O(1) */
void graph_init(Graph *g);

/* Purpose: Free all dynamically allocated edges in the graph. Time complexity: O(V + E) */
void graph_free(Graph *g);

/* Purpose: Find a package index by name, or -1 if absent. Time complexity: O(V) */
int graph_find(const Graph *g, const char *name);

/* Purpose: Add a new package to the registry. Time complexity: O(V) */
GraphResult graph_add_package(Graph *g, const char *name, const char *version);

/* Purpose: Add dependency (pkg -> dep) after cycle and duplicate checks. Time complexity: O(V + E) */
GraphResult graph_add_dep(Graph *g, const char *pkg_name, const char *dep_name);

/* Purpose: Add dependency without cycle check (used when loading test files). Time complexity: O(V + deg(u)) */
GraphResult graph_add_dep_unchecked(Graph *g, const char *pkg_name, const char *dep_name);

/* Purpose: Remove an uninstalled package with no dependents. Time complexity: O(V + E) */
GraphResult graph_remove_package(Graph *g, const char *name);

/* Purpose: Install a package and its dependencies in DFS post-order. Time complexity: O(V + E) */
GraphResult graph_install(Graph *g, const char *name);

/* Purpose: Uninstall a package if no installed package depends on it. Time complexity: O(V + E) */
GraphResult graph_uninstall(Graph *g, const char *name);

/* Purpose: Print an indented DFS dependency tree for a package. Time complexity: O(V + E) */
GraphResult graph_show_tree(const Graph *g, const char *name);

/* Purpose: List all direct and transitive dependents of a package. Time complexity: O(V * (V + E)) */
GraphResult graph_why(const Graph *g, const char *name);

/* Purpose: Detect and print all cycles using white/gray/black DFS. Time complexity: O(V + E) */
int graph_detect_cycles(const Graph *g);

/* Purpose: List all packages, versions, install status, and dependencies. Time complexity: O(V + E) */
void graph_list(const Graph *g);

/* Purpose: Return a human-readable message for a GraphResult code. Time complexity: O(1) */
const char *graph_strerror(GraphResult res);

#endif /* GRAPH_H */

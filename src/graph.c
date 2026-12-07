#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "graph.h"

/* Purpose: Check if a string is non-empty and fits within max_len. Time complexity: O(L) */
static int is_valid_token(const char *s, size_t max_len) {
    size_t len;
    if (s == NULL || s[0] == '\0') {
        return 0;
    }
    len = strlen(s);
    if (len >= max_len) {
        return 0;
    }
    for (size_t i = 0; i < len; i++) {
        if (isspace((unsigned char)s[i])) {
            return 0;
        }
    }
    return 1;
}

/* Purpose: Check if an edge from u to v exists in the adjacency list. Time complexity: O(deg(u)) */
static int has_edge(const Graph *g, int u, int v) {
    const DepEdge *curr = g->nodes[u].deps;
    while (curr != NULL) {
        if (curr->target == v) {
            return 1;
        }
        curr = curr->next;
    }
    return 0;
}

/* Purpose: Insert edge u -> v at the end of u's dependency list. Time complexity: O(deg(u)) */
static GraphResult append_edge(Graph *g, int u, int v) {
    DepEdge *edge = malloc(sizeof(DepEdge));
    if (edge == NULL) {
        return GRAPH_ERR_MEMORY;
    }
    edge->target = v;
    edge->next = NULL;

    if (g->nodes[u].deps == NULL) {
        g->nodes[u].deps = edge;
    } else {
        DepEdge *tail = g->nodes[u].deps;
        while (tail->next != NULL) {
            tail = tail->next;
        }
        tail->next = edge;
    }
    return GRAPH_OK;
}

/* Purpose: Check if target is reachable from start using a hand-written stack. Time complexity: O(V + E) */
static int is_reachable(const Graph *g, int start, int target) {
    int stack[MAX_PACKAGES];
    int visited[MAX_PACKAGES] = {0};
    int top = 0;

    stack[top++] = start;
    visited[start] = 1;

    while (top > 0) {
        int curr = stack[--top];
        if (curr == target) {
            return 1;
        }
        const DepEdge *e = g->nodes[curr].deps;
        while (e != NULL) {
            if (!visited[e->target]) {
                visited[e->target] = 1;
                stack[top++] = e->target;
            }
            e = e->next;
        }
    }
    return 0;
}

/* Purpose: Find first package that depends on target (or -1 if none). Time complexity: O(V + E) */
static int find_dependent(const Graph *g, int target, int only_installed) {
    for (int i = 0; i < g->count; i++) {
        if (i == target) {
            continue;
        }
        if (only_installed && !g->nodes[i].installed) {
            continue;
        }
        if (has_edge(g, i, target)) {
            return i;
        }
    }
    return -1;
}

/* Purpose: Update all edge targets pointing to old_idx to point to new_idx. Time complexity: O(V + E) */
static void remap_edge_indices(Graph *g, int old_idx, int new_idx) {
    for (int i = 0; i < g->count; i++) {
        DepEdge *e = g->nodes[i].deps;
        while (e != NULL) {
            if (e->target == old_idx) {
                e->target = new_idx;
            }
            e = e->next;
        }
    }
}

/* Purpose: Initialize an empty package graph. Time complexity: O(1) */
void graph_init(Graph *g) {
    g->count = 0;
    for (int i = 0; i < MAX_PACKAGES; i++) {
        g->nodes[i].name[0] = '\0';
        g->nodes[i].version[0] = '\0';
        g->nodes[i].installed = 0;
        g->nodes[i].deps = NULL;
    }
}

/* Purpose: Free all dynamically allocated edges in the graph. Time complexity: O(V + E) */
void graph_free(Graph *g) {
    for (int i = 0; i < g->count; i++) {
        DepEdge *curr = g->nodes[i].deps;
        while (curr != NULL) {
            DepEdge *next = curr->next;
            free(curr);
            curr = next;
        }
        g->nodes[i].deps = NULL;
    }
    g->count = 0;
}

/* Purpose: Find a package index by name, or -1 if absent. Time complexity: O(V) */
int graph_find(const Graph *g, const char *name) {
    if (name == NULL) {
        return -1;
    }
    for (int i = 0; i < g->count; i++) {
        if (strcmp(g->nodes[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

/* Purpose: Add a new package to the registry. Time complexity: O(V) */
GraphResult graph_add_package(Graph *g, const char *name, const char *version) {
    if (!is_valid_token(name, MAX_NAME_LEN) || !is_valid_token(version, MAX_VER_LEN)) {
        return GRAPH_ERR_INVALID;
    }
    if (g->count >= MAX_PACKAGES) {
        return GRAPH_ERR_FULL;
    }
    if (graph_find(g, name) != -1) {
        return GRAPH_ERR_DUPLICATE;
    }

    Package *pkg = &g->nodes[g->count];
    strcpy(pkg->name, name);
    strcpy(pkg->version, version);
    pkg->installed = 0;
    pkg->deps = NULL;
    g->count++;
    return GRAPH_OK;
}

/* Purpose: Add dependency (pkg -> dep) after cycle and duplicate checks. Time complexity: O(V + E) */
GraphResult graph_add_dep(Graph *g, const char *pkg_name, const char *dep_name) {
    int u = graph_find(g, pkg_name);
    int v = graph_find(g, dep_name);
    if (u == -1 || v == -1) {
        return GRAPH_ERR_NOT_FOUND;
    }
    if (u == v) {
        return GRAPH_ERR_SELF_DEP;
    }
    if (has_edge(g, u, v)) {
        return GRAPH_ERR_DUP_EDGE;
    }
    if (is_reachable(g, v, u)) {
        return GRAPH_ERR_CYCLE;
    }
    return append_edge(g, u, v);
}

/* Purpose: Add dependency without cycle check (used when loading test files). Time complexity: O(V + deg(u)) */
GraphResult graph_add_dep_unchecked(Graph *g, const char *pkg_name, const char *dep_name) {
    int u = graph_find(g, pkg_name);
    int v = graph_find(g, dep_name);
    if (u == -1 || v == -1) {
        return GRAPH_ERR_NOT_FOUND;
    }
    if (u == v) {
        return GRAPH_ERR_SELF_DEP;
    }
    if (has_edge(g, u, v)) {
        return GRAPH_ERR_DUP_EDGE;
    }
    return append_edge(g, u, v);
}

/* Purpose: Remove an uninstalled package with no dependents. Time complexity: O(V + E) */
GraphResult graph_remove_package(Graph *g, const char *name) {
    int idx = graph_find(g, name);
    if (idx == -1) {
        return GRAPH_ERR_NOT_FOUND;
    }
    if (g->nodes[idx].installed) {
        return GRAPH_ERR_INSTALLED;
    }
    if (find_dependent(g, idx, 0) != -1) {
        return GRAPH_ERR_HAS_DEPENDENTS;
    }

    DepEdge *curr = g->nodes[idx].deps;
    while (curr != NULL) {
        DepEdge *next = curr->next;
        free(curr);
        curr = next;
    }

    int last = g->count - 1;
    if (idx != last) {
        g->nodes[idx] = g->nodes[last];
        remap_edge_indices(g, last, idx);
    }
    g->nodes[last].deps = NULL;
    g->count--;
    return GRAPH_OK;
}

/* Purpose: DFS post-order helper to install dependencies before dependents. Time complexity: O(V + E) */
static int install_dfs(Graph *g, int u, int parent, int color[]) {
    color[u] = COLOR_GRAY;
    DepEdge *e = g->nodes[u].deps;
    while (e != NULL) {
        int v = e->target;
        if (color[v] == COLOR_GRAY) {
            return -1;
        }
        if (color[v] == COLOR_WHITE) {
            if (install_dfs(g, v, u, color) != 0) {
                return -1;
            }
        }
        e = e->next;
    }
    color[u] = COLOR_BLACK;

    if (g->nodes[u].installed) {
        printf("  Skipping %s (%s) - already installed\n",
               g->nodes[u].name, g->nodes[u].version);
    } else {
        g->nodes[u].installed = 1;
        if (parent == -1) {
            printf("  Installing %s (%s) (requested)\n",
                   g->nodes[u].name, g->nodes[u].version);
        } else {
            printf("  Installing %s (%s) (needed by %s)\n",
                   g->nodes[u].name, g->nodes[u].version, g->nodes[parent].name);
        }
    }
    return 0;
}

/* Purpose: Install a package and its dependencies in DFS post-order. Time complexity: O(V + E) */
GraphResult graph_install(Graph *g, const char *name) {
    int root = graph_find(g, name);
    int color[MAX_PACKAGES] = {COLOR_WHITE};

    if (root == -1) {
        return GRAPH_ERR_NOT_FOUND;
    }
    if (g->nodes[root].installed) {
        printf("Package '%s' is already installed.\n", name);
        return GRAPH_OK;
    }
    printf("Resolving install plan for %s:\n", name);
    if (install_dfs(g, root, -1, color) != 0) {
        printf("Error: cycle detected while resolving '%s'. Install aborted.\n", name);
        return GRAPH_ERR_CYCLE;
    }
    return GRAPH_OK;
}

/* Purpose: Uninstall a package if no installed package depends on it. Time complexity: O(V + E) */
GraphResult graph_uninstall(Graph *g, const char *name) {
    int idx = graph_find(g, name);
    if (idx == -1) {
        return GRAPH_ERR_NOT_FOUND;
    }
    if (!g->nodes[idx].installed) {
        printf("Package '%s' is not installed.\n", name);
        return GRAPH_OK;
    }
    int dep = find_dependent(g, idx, 1);
    if (dep != -1) {
        printf("Cannot uninstall '%s': installed package '%s' depends on it.\n",
               name, g->nodes[dep].name);
        return GRAPH_ERR_HAS_DEPENDENTS;
    }
    g->nodes[idx].installed = 0;
    printf("Uninstalled %s (%s).\n", g->nodes[idx].name, g->nodes[idx].version);
    return GRAPH_OK;
}

/* Purpose: Recursive DFS helper to print indented dependency tree. Time complexity: O(V + E) */
static void tree_dfs(const Graph *g, int u, int depth, int shown[], int active[]) {
    for (int i = 0; i < depth; i++) {
        printf("  ");
    }
    if (depth > 0) {
        printf("|- ");
    }
    printf("%s (%s)%s", g->nodes[u].name, g->nodes[u].version,
           g->nodes[u].installed ? " [installed]" : "");

    if (active[u]) {
        printf(" (cycle!)\n");
        return;
    }
    if (shown[u]) {
        printf(" (already shown)\n");
        return;
    }
    printf("\n");

    shown[u] = 1;
    active[u] = 1;
    const DepEdge *e = g->nodes[u].deps;
    while (e != NULL) {
        tree_dfs(g, e->target, depth + 1, shown, active);
        e = e->next;
    }
    active[u] = 0;
}

/* Purpose: Print an indented DFS dependency tree for a package. Time complexity: O(V + E) */
GraphResult graph_show_tree(const Graph *g, const char *name) {
    int root = graph_find(g, name);
    int shown[MAX_PACKAGES] = {0};
    int active[MAX_PACKAGES] = {0};

    if (root == -1) {
        return GRAPH_ERR_NOT_FOUND;
    }
    tree_dfs(g, root, 0, shown, active);
    return GRAPH_OK;
}

/* Purpose: List all direct and transitive dependents of a package using a queue. Time complexity: O(V * (V + E)) */
GraphResult graph_why(const Graph *g, const char *name) {
    int target = graph_find(g, name);
    int queue[MAX_PACKAGES];
    int visited[MAX_PACKAGES] = {0};
    int front = 0, rear = 0, count = 0;

    if (target == -1) {
        return GRAPH_ERR_NOT_FOUND;
    }
    queue[rear++] = target;
    visited[target] = 1;

    printf("Packages that depend on '%s':\n", name);
    while (front < rear) {
        int curr = queue[front++];
        for (int u = 0; u < g->count; u++) {
            if (!visited[u] && has_edge(g, u, curr)) {
                visited[u] = 1;
                queue[rear++] = u;
                count++;
                printf("  %s (%s) [%s]\n", g->nodes[u].name, g->nodes[u].version,
                       (curr == target) ? "direct" : "transitive");
            }
        }
    }
    if (count == 0) {
        printf("  (none)\n");
    }
    return GRAPH_OK;
}

/* Purpose: Reconstruct and print a cycle path from back-edge u -> v. Time complexity: O(V) */
static void print_cycle_path(const Graph *g, int u, int v, const int parent[]) {
    int path[MAX_PACKAGES];
    int len = 0;
    int curr = u;

    while (curr != -1 && curr != v && len < MAX_PACKAGES) {
        path[len++] = curr;
        curr = parent[curr];
    }
    printf("Cycle found: %s", g->nodes[v].name);
    for (int i = len - 1; i >= 0; i--) {
        printf(" -> %s", g->nodes[path[i]].name);
    }
    printf(" -> %s\n", g->nodes[v].name);
}

/* Purpose: DFS helper using white/gray/black coloring to find cycles. Time complexity: O(V + E) */
static void cycle_dfs(const Graph *g, int u, int color[], int parent[], int *found) {
    color[u] = COLOR_GRAY;
    const DepEdge *e = g->nodes[u].deps;
    while (e != NULL) {
        int v = e->target;
        if (color[v] == COLOR_GRAY) {
            *found = 1;
            print_cycle_path(g, u, v, parent);
        } else if (color[v] == COLOR_WHITE) {
            parent[v] = u;
            cycle_dfs(g, v, color, parent, found);
        }
        e = e->next;
    }
    color[u] = COLOR_BLACK;
}

/* Purpose: Detect and print all cycles using white/gray/black DFS. Time complexity: O(V + E) */
int graph_detect_cycles(const Graph *g) {
    int color[MAX_PACKAGES] = {COLOR_WHITE};
    int parent[MAX_PACKAGES];
    int found = 0;

    for (int i = 0; i < g->count; i++) {
        parent[i] = -1;
    }
    for (int i = 0; i < g->count; i++) {
        if (color[i] == COLOR_WHITE) {
            cycle_dfs(g, i, color, parent, &found);
        }
    }
    if (!found) {
        printf("No cycles detected.\n");
    }
    return found;
}

/* Purpose: List all packages, versions, install status, and dependencies. Time complexity: O(V + E) */
void graph_list(const Graph *g) {
    if (g->count == 0) {
        printf("Registry is empty.\n");
        return;
    }
    printf("Packages (%d/%d):\n", g->count, MAX_PACKAGES);
    for (int i = 0; i < g->count; i++) {
        const Package *p = &g->nodes[i];
        printf("  %-16s %-10s [%-13s] -> ", p->name, p->version,
               p->installed ? "installed" : "not installed");
        if (p->deps == NULL) {
            printf("none");
        } else {
            const DepEdge *e = p->deps;
            while (e != NULL) {
                printf("%s%s", g->nodes[e->target].name,
                       (e->next != NULL) ? ", " : "");
                e = e->next;
            }
        }
        printf("\n");
    }
}

/* Purpose: Return a human-readable message for a GraphResult code. Time complexity: O(1) */
const char *graph_strerror(GraphResult res) {
    switch (res) {
        case GRAPH_OK:               return "Success.";
        case GRAPH_ERR_FULL:         return "Registry is full (max 100 packages).";
        case GRAPH_ERR_DUPLICATE:    return "Package already exists.";
        case GRAPH_ERR_NOT_FOUND:    return "Package not found.";
        case GRAPH_ERR_SELF_DEP:     return "A package cannot depend on itself.";
        case GRAPH_ERR_DUP_EDGE:     return "Dependency already exists.";
        case GRAPH_ERR_CYCLE:        return "Rejected: dependency would create a cycle.";
        case GRAPH_ERR_INSTALLED:    return "Cannot remove: package is currently installed.";
        case GRAPH_ERR_HAS_DEPENDENTS: return "Cannot remove: other packages depend on it.";
        case GRAPH_ERR_INVALID:      return "Invalid or over-long name/version.";
        case GRAPH_ERR_MEMORY:       return "Memory allocation failed.";
        default:                     return "Unknown error.";
    }
}

#include <stdio.h>
#include <string.h>
#include "storage.h"

#define LINE_BUF_SIZE 1024

/* Purpose: Pass 1 helper to add package definitions from each non-comment line. Time complexity: O(V^2) */
static void load_packages_pass(Graph *g, FILE *fp) {
    char line[LINE_BUF_SIZE];
    int line_no = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        line_no++;
        char *name = strtok(line, " \t\r\n");
        if (name == NULL || name[0] == '#') {
            continue;
        }
        char *version = strtok(NULL, " \t\r\n");
        if (version == NULL) {
            printf("Line %d: missing version for '%s' (skipped).\n", line_no, name);
            continue;
        }
        GraphResult res = graph_add_package(g, name, version);
        if (res != GRAPH_OK) {
            printf("Line %d (%s): %s\n", line_no, name, graph_strerror(res));
        }
    }
}

/* Purpose: Pass 2 helper to add dependency edges and report missing deps. Time complexity: O(V * E) */
static int load_deps_pass(Graph *g, FILE *fp) {
    char line[LINE_BUF_SIZE];
    int line_no = 0;
    int missing = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        line_no++;
        char *name = strtok(line, " \t\r\n");
        if (name == NULL || name[0] == '#') {
            continue;
        }
        if (strtok(NULL, " \t\r\n") == NULL) {
            continue;
        }
        char *dep = strtok(NULL, " \t\r\n");
        while (dep != NULL) {
            GraphResult res = graph_add_dep_unchecked(g, name, dep);
            if (res == GRAPH_ERR_NOT_FOUND) {
                printf("Line %d: missing dependency '%s' for '%s'.\n", line_no, dep, name);
                missing++;
            } else if (res != GRAPH_OK) {
                printf("Line %d (%s -> %s): %s\n", line_no, name, dep, graph_strerror(res));
            }
            dep = strtok(NULL, " \t\r\n");
        }
    }
    return missing;
}

/* Purpose: Load packages and dependencies from a text file into the graph. Time complexity: O(V * E) */
int storage_load(Graph *g, const char *filepath) {
    FILE *fp = fopen(filepath, "r");
    if (fp == NULL) {
        printf("Error: could not open '%s' for reading.\n", filepath);
        return -1;
    }

    graph_free(g);
    graph_init(g);

    load_packages_pass(g, fp);
    rewind(fp);
    int missing = load_deps_pass(g, fp);
    fclose(fp);

    printf("Loaded %d packages from '%s' (%d missing dependencies).\n",
           g->count, filepath, missing);
    if (g->count > 0) {
        graph_detect_cycles(g);
    }
    return 0;
}

/* Purpose: Save all packages and dependencies from the graph to a text file. Time complexity: O(V + E) */
int storage_save(const Graph *g, const char *filepath) {
    FILE *fp = fopen(filepath, "w");
    if (fp == NULL) {
        printf("Error: could not open '%s' for writing.\n", filepath);
        return -1;
    }

    for (int i = 0; i < g->count; i++) {
        const Package *p = &g->nodes[i];
        fprintf(fp, "%s %s", p->name, p->version);
        const DepEdge *e = p->deps;
        while (e != NULL) {
            fprintf(fp, " %s", g->nodes[e->target].name);
            e = e->next;
        }
        fprintf(fp, "\n");
    }

    fclose(fp);
    printf("Saved %d packages to '%s'.\n", g->count, filepath);
    return 0;
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "graph.h"
#include "storage.h"

#define INPUT_BUF_SIZE 256

/* Purpose: Read a trimmed line from stdin; returns 0 on EOF, -1 if too long, 1 on ok. Time complexity: O(L) */
static int read_line(const char *prompt, char *buf, size_t size) {
    printf("%s", prompt);
    if (fgets(buf, (int)size, stdin) == NULL) {
        return 0;
    }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
        return 1;
    }
    int ch;
    int overflow = 0;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        overflow = 1;
    }
    return overflow ? -1 : 1;
}

/* Purpose: Parse an integer from stdin, rejecting non-numeric or empty input. Time complexity: O(L) */
static int read_int(const char *prompt, int *out) {
    char buf[INPUT_BUF_SIZE];
    int status = read_line(prompt, buf, sizeof(buf));
    if (status == 0) {
        return 0;
    }
    if (status < 0 || buf[0] == '\0') {
        return -1;
    }
    char *end = NULL;
    long val = strtol(buf, &end, 10);
    while (*end != '\0' && isspace((unsigned char)*end)) {
        end++;
    }
    if (*end != '\0') {
        return -1;
    }
    *out = (int)val;
    return 1;
}

/* Purpose: Print the main menu options. Time complexity: O(1) */
static void print_menu(void) {
    printf("\n=== Pincer (C Edition) ===\n");
    printf("1. Add package\n");
    printf("2. Add dependency (A needs B)\n");
    printf("3. Remove package\n");
    printf("4. Install package\n");
    printf("5. Uninstall package\n");
    printf("6. Show dependency tree\n");
    printf("7. Why (list dependents of X)\n");
    printf("8. Detect cycles\n");
    printf("9. List all packages\n");
    printf("10. Load / Save registry\n");
    printf("0. Exit\n");
}

/* Purpose: Prompt for a token into dst and validate length. Time complexity: O(L) */
static int prompt_token(const char *prompt, char *dst, size_t max_len) {
    char buf[INPUT_BUF_SIZE];
    int status = read_line(prompt, buf, sizeof(buf));
    if (status <= 0) {
        printf("Invalid or over-long input.\n");
        return 0;
    }
    if (strlen(buf) >= max_len || buf[0] == '\0') {
        printf("Input must be 1 to %zu characters.\n", max_len - 1);
        return 0;
    }
    strcpy(dst, buf);
    return 1;
}

/* Purpose: Handle menu option 1 (add package). Time complexity: O(V) */
static void handle_add_package(Graph *g) {
    char name[MAX_NAME_LEN];
    char version[MAX_VER_LEN];
    if (!prompt_token("Package name: ", name, sizeof(name))) {
        return;
    }
    if (!prompt_token("Version: ", version, sizeof(version))) {
        return;
    }
    GraphResult res = graph_add_package(g, name, version);
    printf("%s\n", graph_strerror(res));
}

/* Purpose: Handle menu option 2 (add dependency). Time complexity: O(V + E) */
static void handle_add_dep(Graph *g) {
    char pkg[MAX_NAME_LEN];
    char dep[MAX_NAME_LEN];
    if (!prompt_token("Package (A): ", pkg, sizeof(pkg))) {
        return;
    }
    if (!prompt_token("Depends on (B): ", dep, sizeof(dep))) {
        return;
    }
    GraphResult res = graph_add_dep(g, pkg, dep);
    printf("%s\n", graph_strerror(res));
}

/* Purpose: Handle menu option 10 (load or save registry file). Time complexity: O(V * E) */
static void handle_storage(Graph *g) {
    int sub = 0;
    char path[INPUT_BUF_SIZE];
    printf("  1. Load from file\n  2. Save to file\n");
    if (read_int("Choice: ", &sub) != 1 || (sub != 1 && sub != 2)) {
        printf("Invalid storage choice.\n");
        return;
    }
    if (read_line("File path: ", path, sizeof(path)) != 1 || path[0] == '\0') {
        printf("Invalid file path.\n");
        return;
    }
    if (sub == 1) {
        storage_load(g, path);
    } else {
        storage_save(g, path);
    }
}

/* Purpose: Dispatch a single menu choice to the corresponding graph operation. Time complexity: O(V * (V + E)) */
static void dispatch_choice(Graph *g, int choice) {
    char name[MAX_NAME_LEN];
    switch (choice) {
        case 1: handle_add_package(g); break;
        case 2: handle_add_dep(g); break;
        case 3:
            if (prompt_token("Package to remove: ", name, sizeof(name))) {
                printf("%s\n", graph_strerror(graph_remove_package(g, name)));
            }
            break;
        case 4:
            if (prompt_token("Package to install: ", name, sizeof(name))) {
                GraphResult res = graph_install(g, name);
                if (res == GRAPH_ERR_NOT_FOUND) printf("%s\n", graph_strerror(res));
            }
            break;
        case 5:
            if (prompt_token("Package to uninstall: ", name, sizeof(name))) {
                GraphResult res = graph_uninstall(g, name);
                if (res == GRAPH_ERR_NOT_FOUND) printf("%s\n", graph_strerror(res));
            }
            break;
        case 6:
            if (prompt_token("Package for tree: ", name, sizeof(name))) {
                GraphResult res = graph_show_tree(g, name);
                if (res != GRAPH_OK) printf("%s\n", graph_strerror(res));
            }
            break;
        case 7:
            if (prompt_token("Target package (X): ", name, sizeof(name))) {
                GraphResult res = graph_why(g, name);
                if (res != GRAPH_OK) printf("%s\n", graph_strerror(res));
            }
            break;
        case 8: graph_detect_cycles(g); break;
        case 9: graph_list(g); break;
        case 10: handle_storage(g); break;
        default: printf("Invalid menu choice.\n"); break;
    }
}

/* Purpose: Program entry point running the interactive package manager loop. Time complexity: O(1) per iteration */
int main(void) {
    Graph g;
    int choice = -1;

    graph_init(&g);
    while (1) {
        print_menu();
        int status = read_int("Choice: ", &choice);
        if (status == 0) {
            printf("\nExiting.\n");
            break;
        }
        if (status < 0) {
            printf("Invalid input. Please enter a number (0-10).\n");
            continue;
        }
        if (choice == 0) {
            printf("Goodbye!\n");
            break;
        }
        dispatch_choice(&g, choice);
    }
    graph_free(&g);
    return 0;
}

# Pincer (C Edition)

A lightweight, menu-driven package manager written in C11 for **1BAI303 (Data Structures and Applications)** that models package dependencies using a **directed graph (adjacency list)** from scratch.

> **Note:** This is the initial C prototype. Ongoing development of this project is being continued in the [SurakshanHN/Pincer](https://github.com/SurakshanHN/Pincer) repository.

---

## The Problem

Real package managers (`npm`, `pip`, `apt`) must answer dependency questions reliably:
1. In what order should packages be installed so every dependency is ready before the package that needs it?
2. Which packages depend on a given library (directly or transitively) before we uninstall or remove it?
3. Would adding a new dependency create a circular dependency (`A -> B -> ... -> A`) that makes installation impossible?

Pincer simulates this core dependency engine in memory with a fixed registry capacity of **100 packages**, using only the C11 standard library (`stdio.h`, `stdlib.h`, `string.h`, `ctype.h`).

---

## Why a Directed Graph?

A dependency relationship is **directional** (`A -> B` means *A depends on B*, not *B depends on A*) and **many-to-many** (a package can depend on multiple libraries, and a library like `zlib` can be shared by multiple packages). This forms a **Directed Acyclic Graph (DAG)** when valid, or a general directed graph when cycles are tested.

| Data Structure | Why It Does (or Doesn't) Fit |
| :--- | :--- |
| **Directed Graph (Adjacency List)** | **Best fit.** Naturally models asymmetric `A -> B` dependencies, shared/diamond dependencies, DFS post-order installation, reverse-BFS impact analysis (`why`), and white/gray/black cycle detection in $O(V + E)$ time. |
| **Array / Linked List** | Linear structures only store a flat sequence. They cannot represent multi-parent or diamond dependency relationships without duplicating nodes or scanning everything repeatedly. |
| **Tree** | Every node in a tree has at most one parent. Real packages routinely share dependencies (e.g., both `curl` and `web-server` depend on `zlib`), which breaks the single-parent tree invariant. |
| **B-Tree** | Optimized for sorted key lookup and disk block storage, not for arbitrary directed relationships or topological/post-order dependency resolution. |
| **Hash Table** | Great for $O(1)$ name-to-package lookup, but it does not store edges or support graph traversals (install order, cycle detection, dependency trees) on its own. |

---

## Operations & Time Complexity

Let $V$ = number of packages in the registry ($\le 100$) and $E$ = number of dependency links.

| # | Operation | Algorithm / Approach | Time Complexity |
| :-: | :--- | :--- | :--- |
| 1 | Add package | Linear duplicate check + append to node array | $O(V)$ |
| 2 | Add dependency (`A -> B`) | Lookup + edge check + stack-based DFS reachability (`B -> ... -> A`) | $O(V + E)$ |
| 3 | Remove package | Check install flag + scan dependents + free edge list + swap-compact | $O(V + E)$ |
| 4 | Install package | DFS post-order traversal (dependencies before dependents) | $O(V + E)$ |
| 5 | Uninstall package | Scan for installed dependents before clearing `installed` flag | $O(V + E)$ |
| 6 | Show dependency tree | Indented recursive DFS marking already-printed shared nodes | $O(V + E)$ |
| 7 | Why (list dependents) | Reverse BFS using a hand-written queue | $O(V \cdot (V + E))$ |
| 8 | Detect cycles | Whole-graph DFS with white/gray/black coloring + path reconstruction | $O(V + E)$ |
| 9 | List all packages | Iterate over all nodes and their adjacency lists | $O(V + E)$ |
| 10 | Load / Save registry | Two-pass text file load (with missing-dep & cycle checks) / linear save | Load: $O(V \cdot E)$, Save: $O(V + E)$ |

---

## Build & Run

```bash
make all      # Compile with gcc -Wall -Wextra -std=c11
make run      # Run interactively
make demo     # Run scripted demo -> docs/sample_run.txt
make clean    # Remove object files and binary
```

---

## Sample Run Excerpt

```text
Choice: 6
Package for tree: app-bundle (3.0.0)
  |- pincer-cli (1.0.0)
    |- curl (8.6.0)
      |- openssl (3.2.0)
        |- zlib (1.3.1)
      |- zlib (1.3.1) (already shown)
    |- json-c (0.17)
    |- sqlite (3.45.1)
    |- logger (1.2.0)
...
Choice: 4
Package to install: pincer-cli
Resolving install plan for pincer-cli:
  Installing zlib (1.3.1) (needed by openssl)
  Installing openssl (3.2.0) (needed by curl)
  Installing curl (8.6.0) (needed by pincer-cli)
  Installing json-c (0.17) (needed by pincer-cli)
  Installing sqlite (3.45.1) (needed by pincer-cli)
  Installing logger (1.2.0) (needed by pincer-cli)
  Installing pincer-cli (1.0.0) (requested)
```

See [docs/sample_run.txt](docs/sample_run.txt) for the complete scripted run.

---

## Team

| Name | USN | Section | Role |
| :--- | :--- | :--- | :--- |
| **Surakshan HN** | `1DS25AI110` | `AIML-B` | Graph Data Structure & Core Algorithms (`graph.c` / `graph.h`) |


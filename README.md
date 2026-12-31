# Algorithms & Graph Theory Problems (C++)

A collection of foundational graph algorithms and **7 applied graph theory problems** implemented in **C++**. Each program models a classical or real-world problem as a graph, solves it with an appropriate algorithm, and includes built-in test cases along with interactive input validation.

---

## Tech Stack & Engineering Highlights

- **Language & Standard:** C++.
- **Foundational Topics Covered:**
  - Graph representations (directed/undirected, weighted/unweighted, adjacency matrix, adjacency lists)
  - Depth-First Search (DFS)
  - Breadth-First Search (BFS)
  - Minimum Spanning Trees (MST)
  - Topological Sorting
- **Core Algorithms Used in Applications:**
  - Dijkstra's Algorithm (shortest path in weighted graphs)
  - Prim's / Kruskal's Algorithm (Minimum Spanning Tree)
  - Fermat–Torricelli / Steiner Point optimization
  - Bellman-Ford Algorithm (negative-weight cycle detection)
  - Iterative DFS (pathfinding without recursion stack overflow)
  - Hierholzer's Algorithm (Eulerian cycles in multigraphs)
  - Kahn's Algorithm (BFS-based topological sort & cycle detection)
- **Standard Library Data Structures:** `std::vector`, `std::queue`, `std::priority_queue`, `std::unordered_map`, `std::unordered_set`.
- **Input & Safety Design:**
  - Line-based parsing (`std::getline` + `std::istringstream`) with strict validation, overflow protection (`try/catch` around `std::stoi`), and EOF handling.
  - Iterative traversals using explicit stacks/queues to prevent recursion stack overflow on large inputs.
  - Constructor bounds checking (`checkedSize`) and explicit vertex/edge limits (`MAX_VERTICES`, `MAX_EDGES`, `MAX_PREREQUISITES`).

---

## Overview of Applied Problems

| # | Problem | Graph Model | Algorithm | Time Complexity | Space Complexity |
|---|---|---|---|---|---|
| 1 | **Torch and Bridge** | Directed weighted state-space graph | Bitmask states + Dijkstra's Algorithm | `O(2^n * n^2 * log(2^n))` | `O(2^n)` |
| 2 | **Village Electrification** | Complete undirected Euclidean graph | Minimum Spanning Tree (Prim's / Kruskal's) | `O(V^2)` | `O(V^2)` |
| 3 | **Electrification + Extra Point** | Euclidean graph + candidate Steiner point | Fermat–Torricelli Point + MST | `O(V^2)` per candidate | `O(V^2)` |
| 4 | **Currency Exchange Arbitrage** | Complete directed weighted graph (`-ln(rate)`) | Bellman-Ford Negative Cycle Detection | `O(V^3)` | `O(V^2)` |
| 5 | **Maze Problem** | Undirected graph | Iterative DFS + Parent Reconstruction | `O(V + E)` | `O(V + E)` |
| 6 | **Königsberg Bridges** | Undirected multigraph (with `edgeId`) | Euler's Theorem + Hierholzer's Algorithm | `O(V + E)` | `O(V + E)` |
| 7 | **Course Plan** | Directed Acyclic Graph (DAG) | Kahn's Algorithm (Topological Sort) | `O(V + E)` expected | `O(V + E)` |

---

## Detailed Solutions

### Problem 1: General Torch and Bridge Problem
- **Goal:** Given `n` people with crossing times `t_1, ..., t_n`, a bridge that holds at most 2 people at a time, and 1 torch required for every crossing (moving at the slower person's pace), find the minimum-time sequence of crossings to get everyone to the opposite bank.
- **Approach:**
  - Each configuration (who is on the left bank, who is on the right bank, and which side has the torch) is represented as a **bitmask state** vertex.
  - Directed weighted edges connect valid transitions: moving 1 or 2 people from the torch's side to the other side, with edge weight `max(t_i, t_j)`.
  - **Dijkstra's Algorithm** finds the shortest path from the start state (`A1...An -`) to the goal state (`- A1...An`), and parent pointers reconstruct the exact sequence of positions.
  - *Key insight (4-person case `[1, 2, 5, 8]`):* Sending the two slowest people (`5` and `8`) across together—instead of escorting each one with the fastest person (`1`)—reduces the total time from 17 minutes to the optimal **15 minutes**.
- **Complexity:** `O(2^n * n^2 * log(2^n))` time, `O(2^n)` space.

---

### Problem 2: Village Electrification Problem
- **Goal:** Given the coordinates `(x_0, y_0)` of an electricity distribution point and `(x_1, y_1), ..., (x_n, y_n)` of `n` houses, connect all points with the minimum total cable length using Euclidean distance: `d(p, q) = √((x_p - x_q)² + (y_p - y_q)²)`.
- **Approach:**
  - Models the `n + 1` points as a complete undirected weighted graph where each edge weight is the Euclidean distance between two points.
  - Computes the **Minimum Spanning Tree (MST)** using Prim's (or Kruskal's) algorithm so every house is connected to the distribution point with minimal total wire length.
- **Complexity:** `O(V^2)` time (dense Prim's) or `O(V^2 log V)` (Kruskal's), `O(V^2)` space.

---

### Problem 3: Electrification with an Additional Distribution Point
- **Goal:** Using the same `n + 1` coordinates from Problem 2, determine whether adding one extra intermediate distribution point (a **Steiner point**) strictly reduces the total cable length, and output the best tree.
- **Approach:**
  - Computes the baseline MST without any extra point.
  - Evaluates candidate positions for an additional point (such as **Fermat–Torricelli points** of point triples whose interior angles are all `< 120°`, or geometric optimization) and recomputes the MST with the new vertex included.
  - If the new tree has a strictly smaller total weight, outputs the improved tree with the extra point; otherwise, keeps the original MST.
- **Complexity:** `O(V^2)` per candidate evaluation.

---

### Problem 4: Currency Exchange Arbitrage Problem
- **Goal:** Given `n` currencies `c_1, ..., c_n` and exchange rates `r(c_i, c_j)` between every pair, determine whether there is a cycle `x_1, ..., x_k, x_1` that turns `1` unit of `x_1` into more than `1` unit of `x_1`. Output the cycle if one exists, or `0` otherwise.
- **Approach:**
  - A profitable trading cycle satisfies:
    `r(x_1, x_2) * r(x_2, x_3) * ... * r(x_k, x_1) > 1`
  - Taking the negative natural logarithm converts multiplication into addition:
    `-ln(r(x_1, x_2)) - ln(r(x_2, x_3)) - ... - ln(r(x_k, x_1)) < 0`
  - Builds a complete directed graph with edge weights `w(u, v) = -ln(r(u, v))` and runs **Bellman-Ford** for `n` iterations.
  - If any edge relaxes on the `n`-th iteration, a **negative-weight cycle** (arbitrage opportunity) exists. Backtracking `n` steps through `parent[]` guarantees landing inside the cycle, which is then extracted and printed.
- **Complexity:** `O(V * E) = O(V^3)` time, `O(V^2)` space.

---

### Problem 5: Maze Problem
- **Goal:** Given an undirected graph `G` and two vertices `v` and `u`, find a path from `v` to `u` (not necessarily the shortest), or output `0` if no path exists.
- **Approach:**
  - Uses **iterative Depth-First Search (DFS)** with an explicit `std::vector<int>` stack instead of recursion to avoid stack overflow on large graphs (up to 100,000 vertices).
  - Uses a single 1-based `parent` array (`0` = unvisited, `parent[v] = v` = start vertex) to track visited nodes and reconstruct the path from `u` back to `v`.
- **Edge Cases Handled:** Disconnected components (`0`), start equals destination (`v == u`), and invalid user input.
- **Complexity:** `O(V + E)` time, `O(V + E)` space.

---

### Problem 6: Königsberg Bridges Problem (Euler Cycle)
- **Goal:** Given an undirected graph (or multigraph) `G`, find an **Euler cycle**—a closed walk that crosses every edge/bridge exactly once—or output `0` if none exists.
- **Approach:**
  - Implemented with an `UndirectedMultigraph` class supporting **parallel edges** and **self-loops**.
  - **Unique Edge IDs (`AdjEntry { to, edgeId }` + `usedEdge[]`):** Because two landmasses can be connected by multiple bridges, tracking only visited vertices is not enough. Assigning each undirected edge a unique `edgeId` ensures every individual bridge is crossed exactly once.
  - **Euler's Theorem Checks:** Verifies that (1) the graph has at least one edge (edgeless graphs output `0` by convention), (2) every vertex has an even degree, and (3) all non-isolated vertices belong to one connected component.
  - **Hierholzer's Algorithm:** Iteratively builds the cycle using per-vertex adjacency pointers (`nextIdx`), followed by explicit verification that the cycle is closed and every edge was used.
- **Built-in Tests:** Classic 7 Bridges of Königsberg (`0`), connected multigraph with parallel edges and a self-loop, path with 2 odd vertices (`0`), two disconnected triangles (`0`), single self-loop (`1,1`), and a triangle with isolated vertices (`1,2,3,1`).
- **Complexity:** `O(V + E)` time, `O(V + E)` space.

---

### Problem 7: Course Plan Problem (Topological Sort)
- **Goal:** Given courses `c_1, ..., c_n` and prerequisite sets `S_1, ..., S_n`, output a valid order to take all classes one after another so that every prerequisite is completed before its dependent course, or output `0` if circular dependencies make completion impossible.
- **Approach:**
  - Models courses in `CourseGraph` with a directed edge `u → v` whenever `u` is a prerequisite of `v`.
  - Uses `std::unordered_map<std::string, int>` with `emplace()` for single-lookup course registration and `std::unordered_set<int>` adjacency lists for expected `O(1)` duplicate-prerequisite prevention.
  - **Kahn's Algorithm (Iterative BFS Topological Sort):** Queues all courses with in-degree `0`, schedules them one by one, and decrements the in-degrees of dependent courses.
  - **Cycle Detection:** If fewer than `n` courses are scheduled, a cycle (or self-prerequisite) exists and the program outputs `0`.
- **Built-in Tests:** Standard CS curriculum DAG, circular dependency (`A → B → C → A`), self-prerequisite, independent courses with no prerequisites, duplicate prerequisite edges, and a disconnected DAG.
- **Complexity:** `O(V + E)` expected time, `O(V + E)` space.```bash
g++ -std=c++14 -O2 -Wall -Wextra problem6_konigsberg_bridges.cpp -o problem6
./problem6

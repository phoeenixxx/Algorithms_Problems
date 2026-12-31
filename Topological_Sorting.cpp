#include <algorithm>
#include <iostream>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

class DirectedGraph {
private:
    int n;
    vector<vector<int>> adjList;

    static int checkedSize(int vertices) {
        if (vertices < 0) {
            throw invalid_argument("Number of vertices cannot be negative");
        }
        return vertices;
    }

public:
    explicit DirectedGraph(int vertices)
        : n(checkedSize(vertices)),
          adjList(n) {}

    int size() const { return n; }

    const vector<int>& neighbours(int u) const { return adjList.at(u); }

    bool addEdge(int u, int v) {
        if (u < 0 || u >= n || v < 0 || v >= n) {
            cerr << "Invalid edge (" << u << ", " << v << ")\n";
            return false;
        }
        for (size_t i = 0; i < adjList[u].size(); i++) {
            if (adjList[u][i] == v) return true;
        }
        adjList[u].push_back(v);
        return true;
    }
};

struct TopoResult {
    vector<int> order;
    vector<int> cycle;
    bool possible = false;
};

// Kahn's algorithm: O(V + E)
TopoResult kahnSort(const DirectedGraph& g) {
    int n = g.size();
    vector<int> indegree(n, 0);

    for (int u = 0; u < n; u++) {
        for (int v : g.neighbours(u)) {
            indegree[v]++;
        }
    }

    queue<int> q;
    for (int u = 0; u < n; u++) {
        if (indegree[u] == 0) {
            q.push(u);
        }
    }

    TopoResult res;
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        res.order.push_back(u);

        for (int v : g.neighbours(u)) {
            indegree[v]--;
            if (indegree[v] == 0) {
                q.push(v);
            }
        }
    }

    res.possible = ((int)res.order.size() == n);
    if (!res.possible) {
        res.order.clear();
    }
    return res;
}

enum State { UNVISITED, VISITING, VISITED };

bool dfsVisit(const DirectedGraph& g, int u, vector<State>& state,
              vector<int>& path, TopoResult& res) {
    state[u] = VISITING;
    path.push_back(u);

    for (int v : g.neighbours(u)) {
        // Edge to an active vertex means a cycle exists
        if (state[v] == VISITING) {
            res.cycle.assign(find(path.begin(), path.end(), v), path.end());
            res.cycle.push_back(v);
            return false;
        }
        if (state[v] == UNVISITED && !dfsVisit(g, v, state, path, res)) {
            return false;
        }
    }

    path.pop_back();
    state[u] = VISITED;
    res.order.push_back(u);
    return true;
}

// DFS topological sort: O(V + E)
TopoResult dfsSort(const DirectedGraph& g) {
    int n = g.size();
    vector<State> state(n, UNVISITED);
    vector<int> path;
    TopoResult res;

    for (int u = 0; u < n; u++) {
        if (state[u] == UNVISITED && !dfsVisit(g, u, state, path, res)) {
            res.order.clear();
            return res;
        }
    }

    reverse(res.order.begin(), res.order.end());
    res.possible = true;
    return res;
}

void printSequence(const vector<int>& items, const string& separator) {
    for (size_t i = 0; i < items.size(); i++) {
        cout << (i > 0 ? separator : "") << items[i];
    }
    cout << "\n";
}

void printGraph(const DirectedGraph& g) {
    cout << "Rule \"a -> b\" means: a must come before b\n";
    for (int u = 0; u < g.size(); u++) {
        for (int v : g.neighbours(u)) {
            cout << "  " << u << " -> " << v << "\n";
        }
    }
}

void printResults(const DirectedGraph& g) {
    TopoResult kahn = kahnSort(g);
    TopoResult dfs = dfsSort(g);

    if (kahn.possible && dfs.possible) {
        cout << "\nSorting is possible. Read each order from left to right.\n";
        cout << "  Kahn's algorithm: ";
        printSequence(kahn.order, ", ");
        cout << "  DFS algorithm:    ";
        printSequence(dfs.order, ", ");
        cout << "Both orders follow every rule. More than one correct order can exist.\n";
    } else {
        cout << "\nSorting is impossible, because the rules form a cycle:\n  ";
        printSequence(dfs.cycle, " -> ");
        cout << "Each vertex in the cycle would have to come before itself.\n";
    }
}

int main() {
    DirectedGraph g(6);
    int sampleEdges[][2] = {
        {5, 2}, {5, 0}, {4, 0}, {4, 1}, {2, 3}, {3, 1}
    };
    int edgeCount = 6;

    for (int i = 0; i < edgeCount; i++) {
        g.addEdge(sampleEdges[i][0], sampleEdges[i][1]);
    }

    cout << "===== TEST 1: graph without a cycle =====\n";
    printGraph(g);
    printResults(g);

    cout << "\n===== TEST 2: same graph with the rule 1 -> 5 added =====\n";
    g.addEdge(1, 5);
    printResults(g);

    return 0;
}

#include <algorithm>
#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

const int MAX_VERTICES = 100000;
const int MAX_EDGES = 200000;

struct AdjEntry {
    int to;
    int edgeId;
};

class UndirectedMultigraph {
private:
    int n;
    int edgeCount;
    vector<vector<AdjEntry>> adj;
    vector<int> deg;

    static int checkedSize(int vertices) {
        if (vertices < 1 || vertices > MAX_VERTICES) {
            throw invalid_argument("Number of vertices must be between 1 and MAX_VERTICES");
        }
        return vertices;
    }

public:
    // Vertices are numbered 1..n (index 0 is unused)
    explicit UndirectedMultigraph(int vertices)
        : n(checkedSize(vertices)),
          edgeCount(0),
          adj(n + 1),
          deg(n + 1, 0) {}

    int size() const { return n; }
    int edges() const { return edgeCount; }
    int degree(int u) const { return deg.at(u); }
    const vector<AdjEntry>& neighbours(int u) const { return adj.at(u); }

    bool addEdge(int u, int v) {
        if (u < 1 || u > n || v < 1 || v > n || edgeCount >= MAX_EDGES) {
            return false;
        }
        int id = edgeCount;
        edgeCount++;

        if (u == v) {
            // A self-loop contributes 2 to degree and is traversed once
            adj[u].push_back({ u, id });
            deg[u] += 2;
        } else {
            adj[u].push_back({ v, id });
            adj[v].push_back({ u, id });
            deg[u]++;
            deg[v]++;
        }
        return true;
    }
};

struct EulerCycleResult {
    bool exists = false;
    vector<int> cycle;
    vector<int> oddVertices;
    string reason;
};

bool isConnectedOnNonIsolated(const UndirectedMultigraph& g, int startVertex) {
    int n = g.size();
    int activeCount = 0;
    for (int i = 1; i <= n; i++) {
        if (g.degree(i) > 0) activeCount++;
    }

    vector<bool> visited(n + 1, false);
    vector<int> st;
    visited[startVertex] = true;
    st.push_back(startVertex);
    int reached = 0;

    while (!st.empty()) {
        int u = st.back();
        st.pop_back();
        reached++;

        const vector<AdjEntry>& nbrs = g.neighbours(u);
        for (size_t i = 0; i < nbrs.size(); i++) {
            int v = nbrs[i].to;
            if (!visited[v]) {
                visited[v] = true;
                st.push_back(v);
            }
        }
    }

    return reached == activeCount;
}

// Hierholzer's algorithm: O(V + E) time and space.
// Unique edge IDs ensure parallel bridges and self-loops are each crossed once.
EulerCycleResult findEulerCycle(const UndirectedMultigraph& g) {
    EulerCycleResult res;
    int n = g.size();

    // Convention: an edgeless graph has no Euler cycle (outputs 0)
    if (g.edges() == 0) {
        res.reason = "The graph has no edges.";
        return res;
    }

    int startVertex = -1;
    for (int i = 1; i <= n; i++) {
        if (g.degree(i) > 0 && startVertex == -1) {
            startVertex = i;
        }
        if (g.degree(i) % 2 != 0) {
            res.oddVertices.push_back(i);
        }
    }

    if (!res.oddVertices.empty()) {
        res.reason = "Not all vertices have even degree.";
        return res;
    }

    if (!isConnectedOnNonIsolated(g, startVertex)) {
        res.reason = "Vertices with edges are not all in one connected component.";
        return res;
    }

    vector<bool> usedEdge(g.edges(), false);
    vector<size_t> nextIdx(n + 1, 0);
    vector<int> st;
    st.push_back(startVertex);

    while (!st.empty()) {
        int u = st.back();
        const vector<AdjEntry>& nbrs = g.neighbours(u);

        while (nextIdx[u] < nbrs.size() && usedEdge[nbrs[nextIdx[u]].edgeId]) {
            nextIdx[u]++;
        }

        if (nextIdx[u] < nbrs.size()) {
            AdjEntry e = nbrs[nextIdx[u]];
            nextIdx[u]++;
            usedEdge[e.edgeId] = true;
            st.push_back(e.to);
        } else {
            res.cycle.push_back(u);
            st.pop_back();
        }
    }

    reverse(res.cycle.begin(), res.cycle.end());

    bool valid = res.cycle.size() == static_cast<size_t>(g.edges()) + 1 &&
                 res.cycle.front() == res.cycle.back() &&
                 all_of(usedEdge.begin(), usedEdge.end(), [](bool used) { return used; });

    if (!valid) {
        res.cycle.clear();
        res.reason = "Failed to construct a valid Euler cycle.";
        return res;
    }

    res.exists = true;
    res.reason = "All non-isolated vertices are connected and have even degree.";
    return res;
}

// Strict assignment output: prints only the Euler cycle or 0
void printAssignmentOutput(const UndirectedMultigraph& g) {
    EulerCycleResult res = findEulerCycle(g);

    if (!res.exists) {
        cout << "0\n";
        return;
    }

    for (size_t i = 0; i < res.cycle.size(); i++) {
        cout << (i > 0 ? "," : "") << res.cycle[i];
    }
    cout << "\n";
}

// Descriptive demonstration output
void solve(const UndirectedMultigraph& g) {
    EulerCycleResult res = findEulerCycle(g);

    if (!res.exists) {
        cout << "Answer:   No Euler cycle exists.\n";
        cout << "Reason:   " << res.reason << "\n";
        if (!res.oddVertices.empty()) {
            cout << "Odd deg:  ";
            for (size_t i = 0; i < res.oddVertices.size(); i++) {
                cout << (i > 0 ? ", " : "") << res.oddVertices[i];
            }
            cout << "\n";
        }
        cout << "Output:   0\n";
        return;
    }

    cout << "Answer:   Yes, edges traversed: " << (res.cycle.size() - 1) << "\n";
    cout << "Route:    ";
    for (size_t i = 0; i < res.cycle.size(); i++) {
        cout << (i > 0 ? " -> " : "") << res.cycle[i];
    }
    cout << "\nOutput:   ";
    printAssignmentOutput(g);
}

bool parseNumbers(const string& line, int count, int minVal, int maxVal, vector<int>& out) {
    out.clear();
    istringstream words(line);
    string word;

    while (words >> word) {
        if (word.size() > 9 || word.find_first_not_of("0123456789") != string::npos) {
            return false;
        }
        int value = 0;
        try {
            value = stoi(word);
        } catch (const exception&) {
            return false;
        }
        if (value < minVal || value > maxVal) return false;
        out.push_back(value);
    }
    return (int)out.size() == count;
}

bool readNumbers(const string& prompt, int count, int minVal, int maxVal, vector<int>& out) {
    string line;
    while (true) {
        cout << prompt << flush;
        if (!getline(cin, line)) {
            cout << "\nNo input received.\n";
            return false;
        }
        if (parseNumbers(line, count, minVal, maxVal, out)) return true;
        cout << "Invalid input. Please enter " << count << " whole number(s) from "
             << minVal << " to " << maxVal << ".\n";
    }
}

bool readVerticesAndEdges(int& n, int& m) {
    string line;
    vector<int> vals;
    while (true) {
        cout << "Enter n and m separated by a space (1 <= n <= " << MAX_VERTICES
             << ", 0 <= m <= " << MAX_EDGES << ", example: 4 7): " << flush;
        if (!getline(cin, line)) {
            cout << "\nNo input received.\n";
            return false;
        }
        if (parseNumbers(line, 2, 0, MAX_EDGES, vals) &&
            vals[0] >= 1 && vals[0] <= MAX_VERTICES &&
            vals[1] >= 0 && vals[1] <= MAX_EDGES) {
            n = vals[0];
            m = vals[1];
            return true;
        }
        cout << "Invalid input. Enter two whole numbers: n (1 to " << MAX_VERTICES
             << ") and m (0 to " << MAX_EDGES << ").\n";
    }
}

void printExplanation() {
    cout << "===== Konigsberg Bridges Problem (Euler Cycle) =====\n"
         << "Determines whether an undirected graph (or multigraph) has an Euler cycle:\n"
         << "a closed walk that crosses every edge/bridge exactly once.\n"
         << "- Euler's theorem: an Euler cycle exists iff all non-isolated vertices are\n"
         << "  connected and every vertex has even degree.\n"
         << "- Algorithm: Hierholzer's algorithm in O(V + E) time and space using\n"
         << "  unique edge IDs to handle parallel bridges and self-loops.\n"
         << "- Convention: a graph with 0 edges outputs 0.\n"
         << "- Vertices are numbered from 1 to n.\n"
         << "- Output: v_1,v_2,...,v_1 if an Euler cycle exists, or 0 otherwise.\n\n";
}

int main() {
    printExplanation();

    // Test 1: Classic 7 Bridges of Konigsberg (degrees: 3, 5, 3, 3 -> 0)
    UndirectedMultigraph konigsberg(4);
    int kEdges[7][2] = {
        {1, 2}, {1, 2}, {1, 4}, {2, 3}, {2, 3}, {2, 4}, {3, 4}
    };
    for (int i = 0; i < 7; i++) {
        konigsberg.addEdge(kEdges[i][0], kEdges[i][1]);
    }
    cout << "===== Test 1: Classic 7 Bridges of Konigsberg (expects 0) =====\n";
    solve(konigsberg);

    // Test 2: Connected multigraph with parallel edges and a self-loop (6 edges -> 7 vertices)
    UndirectedMultigraph eulerGraph(4);
    int eEdges[6][2] = {
        {1, 2}, {1, 2}, {2, 3}, {3, 4}, {4, 2}, {1, 1}
    };
    for (int i = 0; i < 6; i++) {
        eulerGraph.addEdge(eEdges[i][0], eEdges[i][1]);
    }
    cout << "\n===== Test 2: Connected multigraph with all even degrees (expects cycle) =====\n";
    solve(eulerGraph);

    // Test 3: Path 1-2-3 (2 odd vertices: Euler trail only, no cycle -> 0)
    UndirectedMultigraph trailOnly(3);
    trailOnly.addEdge(1, 2);
    trailOnly.addEdge(2, 3);
    cout << "\n===== Test 3: Path 1-2-3 (2 odd vertices, expects 0) =====\n";
    solve(trailOnly);

    // Test 4: Two disconnected triangles (all even degrees, not connected -> 0)
    UndirectedMultigraph disconnected(6);
    disconnected.addEdge(1, 2);
    disconnected.addEdge(2, 3);
    disconnected.addEdge(3, 1);
    disconnected.addEdge(4, 5);
    disconnected.addEdge(5, 6);
    disconnected.addEdge(6, 4);
    cout << "\n===== Test 4: Two disconnected triangles (expects 0) =====\n";
    solve(disconnected);

    // Test 5: Single self-loop (1-1 -> expects 1,1)
    UndirectedMultigraph singleLoop(1);
    singleLoop.addEdge(1, 1);
    cout << "\n===== Test 5: Single self-loop (expects 1,1) =====\n";
    solve(singleLoop);

    // Test 6: Triangle with isolated vertices 4 and 5 (expects 1,2,3,1)
    UndirectedMultigraph withIsolated(5);
    withIsolated.addEdge(1, 2);
    withIsolated.addEdge(2, 3);
    withIsolated.addEdge(3, 1);
    cout << "\n===== Test 6: Graph with isolated vertices 4 and 5 (expects 1,2,3,1) =====\n";
    solve(withIsolated);

    cout << "\n===== Your input =====\n";
    int n = 0;
    int m = 0;
    if (!readVerticesAndEdges(n, m)) {
        return 0;
    }

    UndirectedMultigraph g(n);
    vector<int> x;
    if (m > 0) {
        cout << "Enter each edge/bridge as two vertices from 1 to " << n
             << " (example: 1 2). Parallel edges and self-loops are allowed.\n";
    }
    for (int i = 0; i < m; i++) {
        string prompt = "  Edge " + to_string(i + 1) + " of " + to_string(m) + ": ";
        if (!readNumbers(prompt, 2, 1, n, x)) return 0;
        if (!g.addEdge(x[0], x[1])) {
            cerr << "Invalid edge.\n";
            return 1;
        }
    }

    cout << "\n===== Result =====\n";
    solve(g);

    return 0;
}

#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

const int MAX_VERTICES = 100000;
const int MAX_EDGES = 200000;

using Graph = vector<vector<int>>;  // vertices are 1..n, index 0 is unused

void addEdge(Graph& g, int a, int b) {
    g[a].push_back(b);
    g[b].push_back(a);
}

// Iterative DFS, O(V + E). Returns an empty vector if there is no path.
vector<int> findPath(const Graph& g, int v, int u) {
    vector<int> parent(g.size(), 0);  // 0 means not visited
    vector<int> st = { v };
    parent[v] = v;

    while (!st.empty()) {
        int cur = st.back();
        st.pop_back();

        if (cur == u) {
            vector<int> path = { u };
            while (path.back() != v) {
                path.push_back(parent[path.back()]);
            }
            reverse(path.begin(), path.end());
            return path;
        }

        for (int next : g[cur]) {
            if (parent[next] == 0) {
                parent[next] = cur;
                st.push_back(next);
            }
        }
    }

    return {};
}

void solve(const Graph& g, int v, int u) {
    vector<int> path = findPath(g, v, u);

    cout << "Question: is there a path from " << v << " to " << u << "?\n";
    if (path.empty()) {
        cout << "Answer:   No, vertex " << u << " cannot be reached from vertex " << v << ".\n";
        cout << "Output:   0\n";
        return;
    }

    cout << "Answer:   Yes, edges used: " << path.size() - 1 << "\n";
    cout << "Route:    ";
    for (size_t i = 0; i < path.size(); i++) {
        cout << (i > 0 ? " -> " : "") << path[i];
    }
    cout << "\nOutput:   ";
    for (size_t i = 0; i < path.size(); i++) {
        cout << (i > 0 ? "," : "") << path[i];
    }
    cout << "\n";
}

// Accepts exactly `count` whole numbers, each between minVal and maxVal
bool parseNumbers(const string& line, int count, int minVal, int maxVal, vector<int>& out) {
    out.clear();
    istringstream words(line);
    string word;

    while (words >> word) {
        if (word.size() > 9 || word.find_first_not_of("0123456789") != string::npos) {
            return false;
        }
        int value = stoi(word);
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

void printExplanation() {
    cout << "===== Maze Problem =====\n"
        << "Finds a path (not necessarily the shortest) from vertex v to vertex u\n"
        << "in an undirected graph G.\n"
        << "- Algorithm: iterative Depth-First Search in O(V + E) time.\n"
        << "- Vertices are numbered from 1 to n.\n"
        << "- Output: v,x_1,...,x_k,u, or 0 if such a path does not exist.\n\n";
}

int main() {
    printExplanation();

    Graph demo(8);
    int demoEdges[][2] = { {1, 2}, {1, 5}, {2, 3}, {3, 4}, {5, 4}, {6, 7} };
    for (const auto& e : demoEdges) {
        addEdge(demo, e[0], e[1]);
    }

    cout << "Demo graph used in the tests:\n"
        << "  Part 1: edges 1-2, 1-5, 2-3, 3-4, 5-4\n"
        << "  Part 2: edges 6-7 (not connected to part 1)\n\n";

    cout << "===== Test 1: Two vertices in the same part =====\n";
    solve(demo, 1, 4);
    cout << "\n===== Test 2: Two vertices in different parts =====\n";
    solve(demo, 1, 7);
    cout << "\n===== Test 3: Start and target are the same =====\n";
    solve(demo, 3, 3);

    cout << "\n===== Your input =====\n";
    vector<int> x;

    if (!readNumbers("Enter number of vertices n (1 to " + to_string(MAX_VERTICES) + "): ",
            1, 1, MAX_VERTICES, x)) {
        return 0;
    }
    int n = x[0];

    if (!readNumbers("Enter number of edges m (0 to " + to_string(MAX_EDGES) + "): ",
            1, 0, MAX_EDGES, x)) {
        return 0;
    }
    int m = x[0];

    Graph g(n + 1);
    if (m > 0) {
        cout << "Enter each edge as two vertices from 1 to " << n << " (example: 1 2).\n";
    }
    for (int i = 0; i < m; i++) {
        string prompt = "  Edge " + to_string(i + 1) + " of " + to_string(m) + ": ";
        if (!readNumbers(prompt, 2, 1, n, x)) return 0;
        addEdge(g, x[0], x[1]);
    }

    if (!readNumbers("Enter start and target vertices (v u): ", 2, 1, n, x)) {
        return 0;
    }

    cout << "\n===== Result =====\n";
    solve(g, x[0], x[1]);

    return 0;
}

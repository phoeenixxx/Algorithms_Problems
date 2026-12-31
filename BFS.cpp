#include <algorithm>
#include <iostream>
#include <queue>
#include <stdexcept>
#include <vector>

using namespace std;

class Graph {
private:
    int n;
    bool directed;
    vector<vector<int>> adjList;

    static int checkedSize(int vertices) {
        if (vertices < 0) {
            throw invalid_argument("Number of vertices cannot be negative");
        }
        return vertices;
    }

    void insertDirected(int u, int v) {
        for (size_t i = 0; i < adjList[u].size(); i++) {
            if (adjList[u][i] == v) return;
        }
        adjList[u].push_back(v);
    }

public:
    Graph(int vertices, bool isDirected = false)
        : n(checkedSize(vertices)),
          directed(isDirected),
          adjList(n) {}

    int size() const { return n; }

    const vector<int>& neighbours(int u) const { return adjList.at(u); }

    bool addEdge(int u, int v) {
        if (u < 0 || u >= n || v < 0 || v >= n) {
            cerr << "Invalid edge (" << u << ", " << v << ")\n";
            return false;
        }
        insertDirected(u, v);
        if (!directed && u != v) {
            insertDirected(v, u);
        }
        return true;
    }
};

struct BFSResult {
    vector<int> order;
    vector<int> dist;
    vector<int> parent;
};

BFSResult bfs(const Graph& g, int start) {
    if (start < 0 || start >= g.size()) {
        throw out_of_range("Start vertex out of range");
    }

    BFSResult res;
    res.dist.assign(g.size(), -1);
    res.parent.assign(g.size(), -1);

    queue<int> q;
    // Mark visited on push so each vertex enters the queue at most once
    res.dist[start] = 0;
    q.push(start);

    while (!q.empty()) {
        int u = q.front();
        q.pop();
        res.order.push_back(u);

        const vector<int>& adj = g.neighbours(u);
        for (size_t i = 0; i < adj.size(); i++) {
            int v = adj[i];
            if (res.dist[v] == -1) {
                res.dist[v] = res.dist[u] + 1;
                res.parent[v] = u;
                q.push(v);
            }
        }
    }

    return res;
}

vector<int> reconstructPath(int target, const vector<int>& dist, const vector<int>& parent) {
    if (dist.at(target) == -1) return {};

    vector<int> path;
    for (int cur = target; cur != -1; cur = parent.at(cur)) {
        path.push_back(cur);
    }
    reverse(path.begin(), path.end());
    return path;
}

int main() {
    int n = 8;
    int sampleEdges[][2] = {
        {0, 1}, {0, 2}, {1, 3}, {1, 4}, {2, 5}, {4, 5}, {6, 7}
    };
    int edgeCount = 7;

    Graph g(n, false);
    for (int i = 0; i < edgeCount; i++) {
        g.addEdge(sampleEdges[i][0], sampleEdges[i][1]);
    }

    int start = 0;
    BFSResult res = bfs(g, start);

    cout << "BFS order from " << start << ":";
    for (size_t i = 0; i < res.order.size(); i++) {
        cout << " " << res.order[i];
    }
    cout << "\n\nShortest unweighted paths from " << start << ":\n";

    for (int v = 0; v < n; v++) {
        cout << "Vertex " << v << ": ";
        if (res.dist[v] == -1) {
            cout << "unreachable\n";
            continue;
        }
        vector<int> path = reconstructPath(v, res.dist, res.parent);
        cout << "distance=" << res.dist[v] << ", path=";
        for (size_t i = 0; i < path.size(); i++) {
            cout << (i > 0 ? "->" : "") << path[i];
        }
        cout << "\n";
    }

    return 0;
}

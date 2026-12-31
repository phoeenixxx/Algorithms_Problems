#include <algorithm>
#include <functional>
#include <iostream>
#include <numeric>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

struct Edge {
    int u;
    int v;
    int w;
};

class DisjointSets {
private:
    vector<int> parent;
    vector<int> rank;

public:
    explicit DisjointSets(int n) : parent(n), rank(n, 0) {
        iota(parent.begin(), parent.end(), 0);
    }

    int find(int x) {
        if (parent.at(x) != x) {
            parent[x] = find(parent[x]);
        }
        return parent[x];
    }

    bool unite(int a, int b) {
        int ra = find(a);
        int rb = find(b);
        if (ra == rb) return false;

        if (rank[ra] < rank[rb]) {
            parent[ra] = rb;
        } else if (rank[ra] > rank[rb]) {
            parent[rb] = ra;
        } else {
            parent[rb] = ra;
            rank[ra]++;
        }
        return true;
    }
};

struct MSTResult {
    vector<Edge> edges;
    long long totalWeight = 0;
    bool connected = false;
};

// Time complexity: O(E log E)
MSTResult kruskalMST(int n, const vector<Edge>& edges) {
    if (n < 0) {
        throw invalid_argument("Number of vertices cannot be negative");
    }

    vector<Edge> sorted = edges;
    sort(sorted.begin(), sorted.end(), [](const Edge& a, const Edge& b) {
        if (a.w != b.w) return a.w < b.w;
        if (a.u != b.u) return a.u < b.u;
        return a.v < b.v;
    });

    DisjointSets dsu(n);
    MSTResult res;

    for (size_t i = 0; i < sorted.size(); i++) {
        const Edge& e = sorted[i];
        if (e.u < 0 || e.u >= n || e.v < 0 || e.v >= n) {
            cerr << "Invalid edge (" << e.u << ", " << e.v << ")\n";
            continue;
        }
        if (dsu.unite(e.u, e.v)) {
            res.edges.push_back(e);
            res.totalWeight += e.w;
        }
    }

    res.connected = (n == 0) || ((int)res.edges.size() == n - 1);
    return res;
}

struct HeapItem {
    int w;
    int from;
    int to;

    bool operator>(const HeapItem& other) const {
        return w > other.w;
    }
};

// Time complexity: O(E log E)
MSTResult primMST(int n, const vector<Edge>& edges, int start = 0) {
    if (n < 0) {
        throw invalid_argument("Number of vertices cannot be negative");
    }

    MSTResult res;
    if (n == 0) {
        res.connected = true;
        return res;
    }
    if (start < 0 || start >= n) {
        throw out_of_range("Start vertex out of range");
    }

    vector<vector<pair<int, int>>> adj(n);
    for (size_t i = 0; i < edges.size(); i++) {
        const Edge& e = edges[i];
        if (e.u < 0 || e.u >= n || e.v < 0 || e.v >= n) {
            cerr << "Invalid edge (" << e.u << ", " << e.v << ")\n";
            continue;
        }
        adj[e.u].push_back({e.w, e.v});
        if (e.u != e.v) {
            adj[e.v].push_back({e.w, e.u});
        }
    }

    priority_queue<HeapItem, vector<HeapItem>, greater<HeapItem>> pq;
    vector<bool> inTree(n, false);

    for (int k = 0; k < n; k++) {
        int s = (start + k) % n;
        if (inTree[s]) continue;
        pq.push({0, -1, s});

        while (!pq.empty()) {
            HeapItem cur = pq.top();
            pq.pop();

            if (inTree[cur.to]) continue;
            inTree[cur.to] = true;

            if (cur.from != -1) {
                res.edges.push_back({cur.from, cur.to, cur.w});
                res.totalWeight += cur.w;
            }

            for (size_t i = 0; i < adj[cur.to].size(); i++) {
                int w = adj[cur.to][i].first;
                int v = adj[cur.to][i].second;
                if (!inTree[v]) {
                    pq.push({w, cur.to, v});
                }
            }
        }
    }

    res.connected = ((int)res.edges.size() == n - 1);
    return res;
}

void printMST(const string& title, const MSTResult& res) {
    cout << title << ":\n";
    for (size_t i = 0; i < res.edges.size(); i++) {
        cout << "  " << res.edges[i].u << " - " << res.edges[i].v
             << " (weight " << res.edges[i].w << ")\n";
    }
    cout << "  Total weight: " << res.totalWeight
         << ", connected: " << (res.connected ? "yes" : "no") << "\n";
}

int main() {
    int n = 7;
    vector<Edge> edges = {
        {0, 1, 7}, {0, 3, 5}, {1, 2, 8}, {1, 3, 9}, {1, 4, 7}, {2, 4, 5},
        {3, 4, 15}, {3, 5, 6}, {4, 5, 8}, {4, 6, 9}, {5, 6, 11}
    };

    MSTResult kRes = kruskalMST(n, edges);
    MSTResult pRes = primMST(n, edges, 0);

    printMST("Kruskal MST", kRes);
    printMST("Prim MST", pRes);

    vector<Edge> disconnectedEdges = {{0, 1, 2}, {2, 3, 4}};
    printMST("Kruskal on disconnected graph", kruskalMST(4, disconnectedEdges));
    printMST("Prim on disconnected graph", primMST(4, disconnectedEdges));

    return 0;
}

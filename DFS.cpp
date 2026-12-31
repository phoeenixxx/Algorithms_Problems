#include <iostream>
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

struct DFSResult {
    vector<int> order;
    vector<int> parent;
    vector<int> disc;
    vector<int> fin;
    vector<vector<int>> components;
};

void dfsRecursiveVisit(const Graph& g, int u, int& timer, vector<bool>& visited,
                       DFSResult& res, vector<int>& compOrder) {
    visited[u] = true;
    timer++;
    res.disc[u] = timer;
    res.order.push_back(u);
    compOrder.push_back(u);

    const vector<int>& adj = g.neighbours(u);
    for (size_t i = 0; i < adj.size(); i++) {
        int v = adj[i];
        if (!visited[v]) {
            res.parent[v] = u;
            dfsRecursiveVisit(g, v, timer, visited, res, compOrder);
        }
    }

    timer++;
    res.fin[u] = timer;
}

DFSResult dfsRecursiveFull(const Graph& g) {
    int n = g.size();
    DFSResult res;
    res.parent.assign(n, -1);
    res.disc.assign(n, 0);
    res.fin.assign(n, 0);

    vector<bool> visited(n, false);
    int timer = 0;

    for (int s = 0; s < n; s++) {
        if (!visited[s]) {
            vector<int> compOrder;
            dfsRecursiveVisit(g, s, timer, visited, res, compOrder);
            res.components.push_back(compOrder);
        }
    }
    return res;
}

struct Frame {
    int u;
    size_t nextIdx;
};

DFSResult dfsIterativeFull(const Graph& g) {
    int n = g.size();
    DFSResult res;
    res.parent.assign(n, -1);
    res.disc.assign(n, 0);
    res.fin.assign(n, 0);

    vector<bool> visited(n, false);
    vector<Frame> st;
    int timer = 0;

    for (int s = 0; s < n; s++) {
        if (visited[s]) continue;

        vector<int> compOrder;
        visited[s] = true;
        timer++;
        res.disc[s] = timer;
        res.order.push_back(s);
        compOrder.push_back(s);
        st.push_back({s, 0});

        while (!st.empty()) {
            Frame& top = st.back();
            const vector<int>& adj = g.neighbours(top.u);

            if (top.nextIdx < adj.size()) {
                int v = adj[top.nextIdx];
                top.nextIdx++;
                if (!visited[v]) {
                    visited[v] = true;
                    res.parent[v] = top.u;
                    timer++;
                    res.disc[v] = timer;
                    res.order.push_back(v);
                    compOrder.push_back(v);
                    st.push_back({v, 0});
                }
            } else {
                timer++;
                res.fin[top.u] = timer;
                st.pop_back();
            }
        }
        res.components.push_back(compOrder);
    }
    return res;
}

void printOrder(const vector<int>& order) {
    for (size_t i = 0; i < order.size(); i++) {
        cout << " " << order[i];
    }
    cout << "\n";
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

    DFSResult rec = dfsRecursiveFull(g);
    DFSResult iter = dfsIterativeFull(g);

    cout << "Recursive full DFS order:";
    printOrder(rec.order);

    cout << "Iterative full DFS order:";
    printOrder(iter.order);

    bool identical = (rec.order == iter.order) &&
                     (rec.parent == iter.parent) &&
                     (rec.disc == iter.disc) &&
                     (rec.fin == iter.fin);
    cout << "Recursive and iterative results match: " << (identical ? "yes" : "no") << "\n\n";

    cout << "Connected Components:\n";
    for (size_t c = 0; c < iter.components.size(); c++) {
        cout << "Component " << c + 1 << ":";
        printOrder(iter.components[c]);
    }

    cout << "\nTimestamps (discovery / finish) and parent:\n";
    for (int u = 0; u < n; u++) {
        cout << "Vertex " << u << ": d=" << iter.disc[u] << ", f=" << iter.fin[u]
             << ", parent=" << iter.parent[u] << "\n";
    }

    Graph dg(4, true);
    dg.addEdge(0, 1);
    dg.addEdge(0, 2);
    dg.addEdge(2, 3);
    dg.addEdge(3, 1);

    DFSResult dRes = dfsIterativeFull(dg);
    cout << "\nDirected DFS order:";
    printOrder(dRes.order);

    return 0;
}

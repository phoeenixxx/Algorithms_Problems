#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace std;

const int NO_EDGE = numeric_limits<int>::max();

struct Edge {
    int to;
    int weight;
};

class Graph {
private:
    int n;
    bool directed;
    bool weighted;
    vector<vector<int>> matrix;
    vector<vector<Edge>> adjList;

    static int checkedSize(int vertices) {
        if (vertices < 0) {
            throw invalid_argument("Number of vertices cannot be negative");
        }
        return vertices;
    }

    // Adds the edge u -> v, or updates its weight if it already exists
    void insertDirected(int u, int v, int w) {
        matrix[u][v] = w;
        for (Edge& e : adjList[u]) {
            if (e.to == v) {
                e.weight = w;
                return;
            }
        }
        adjList[u].push_back({ v, w });
    }

public:
    Graph(int vertices, bool isDirected, bool isWeighted)
        : n(checkedSize(vertices)),
        directed(isDirected),
        weighted(isWeighted),
        matrix(n, vector<int>(n, NO_EDGE)),
        adjList(n) {
    }

    int size() const { return n; }

    const vector<Edge>& neighbours(int u) const { return adjList.at(u); }

    // Returns false if a vertex is out of range
    bool addEdge(int u, int v, int w = 1) {
        if (u < 0 || u >= n || v < 0 || v >= n) {
            cerr << "Invalid edge (" << u << ", " << v << ")\n";
            return false;
        }
        int edgeWeight = weighted ? w : 1;

        insertDirected(u, v, edgeWeight);
        // A self-loop in an undirected graph is stored only once
        if (!directed && u != v) {
            insertDirected(v, u, edgeWeight);
        }
        return true;
    }

    void printMatrix() const {
        cout << "Adjacency Matrix:\n    ";
        for (int j = 0; j < n; j++) {
            cout << setw(4) << j;
        }
        cout << "\n";

        for (int i = 0; i < n; i++) {
            cout << setw(3) << i << ":";
            for (int j = 0; j < n; j++) {
                if (matrix[i][j] == NO_EDGE) {
                    cout << setw(4) << ".";
                }
                else {
                    cout << setw(4) << matrix[i][j];
                }
            }
            cout << "\n";
        }
    }

    void printList() const {
        cout << "\n Neighbourhood Lists:\n";
        for (int i = 0; i < n; i++) {
            cout << setw(3) << i << ":";
            for (size_t k = 0; k < adjList[i].size(); k++) {
                cout << " " << adjList[i][k].to;
                if (weighted) {
                    cout << "(" << adjList[i][k].weight << ")";
                }
            }
            cout << "\n";
        }
    }
};

int main() {
    int n = 5;
    // Edges {u, v, weight}; includes weight 0 to distinguish 0 from NO_EDGE
    int sampleEdges[][3] = {
        {0, 1, 4},
        {0, 2, 0},
        {1, 3, 7},
        {2, 1, 2},
        {2, 4, 5},
        {3, 4, 3}
    };
    int edgeCount = 6;
    bool flags[] = { false, true };

    for (int d = 0; d < 2; d++) {
        for (int w = 0; w < 2; w++) {
            bool isDirected = flags[d];
            bool isWeighted = flags[w];

            cout << "=== " << (isDirected ? "Directed" : "Undirected") << " and "
                << (isWeighted ? "Weighted" : "Unweighted") << " ===\n";

            Graph g(n, isDirected, isWeighted);
            for (int i = 0; i < edgeCount; i++) {
                g.addEdge(sampleEdges[i][0], sampleEdges[i][1], sampleEdges[i][2]);
            }

            g.printMatrix();
            g.printList();
            cout << "\n";
        }
    }

    return 0;
}

#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

const int MAX_HOUSES = 5000;

struct Point {
    double x = 0.0;
    double y = 0.0;
};

struct MSTEdge {
    int u = 0;
    int v = 0;
    double weight = 0.0;
};

struct MSTResult {
    vector<MSTEdge> edges;
    double totalWeight = 0.0;
};

double euclideanDistance(const Point& a, const Point& b) {
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    return sqrt(dx * dx + dy * dy);
}

// O(V^2) Prim's algorithm for dense complete geometric graphs, starting at point 0
MSTResult primDenseMST(const vector<Point>& pts) {
    int m = (int)pts.size();
    MSTResult res;
    if (m <= 1) return res;

    const double INF = numeric_limits<double>::infinity();
    vector<double> minDist(m, INF);
    vector<int> parent(m, -1);
    vector<bool> inTree(m, false);

    minDist[0] = 0.0;

    for (int step = 0; step < m; step++) {
        int u = -1;
        for (int i = 0; i < m; i++) {
            if (!inTree[i] && (u == -1 || minDist[i] < minDist[u])) {
                u = i;
            }
        }

        inTree[u] = true;
        if (parent[u] != -1) {
            res.edges.push_back({ parent[u], u, minDist[u] });
            res.totalWeight += minDist[u];
        }

        for (int v = 0; v < m; v++) {
            if (!inTree[v]) {
                double d = euclideanDistance(pts[u], pts[v]);
                if (d < minDist[v]) {
                    minDist[v] = d;
                    parent[v] = u;
                }
            }
        }
    }

    return res;
}

string pointLabel(int idx) {
    if (idx == 0) return "Distribution point (0)";
    return "House " + to_string(idx);
}

void solve(const vector<Point>& pts) {
    MSTResult res = primDenseMST(pts);

    cout << fixed << setprecision(4);
    if (res.edges.empty()) {
        cout << "No cables needed (there are no houses to connect).\n";
        cout << "Total minimal cable length: 0.0000\n";
        return;
    }

    cout << "Optimal cable connections:\n";
    for (size_t i = 0; i < res.edges.size(); i++) {
        const MSTEdge& e = res.edges[i];
        cout << "  " << (i + 1) << ". "
            << pointLabel(e.u) << " (" << pts[e.u].x << ", " << pts[e.u].y << ")"
            << " -- "
            << pointLabel(e.v) << " (" << pts[e.v].x << ", " << pts[e.v].y << ")"
            << "   | length = " << e.weight << "\n";
    }
    cout << "Total minimal cable length: " << res.totalWeight << "\n";
}

bool parseHouseCount(const string& line, int& n) {
    istringstream iss(line);
    string token;
    if (!(iss >> token)) return false;

    // Reject extra trailing tokens on the same line
    string extra;
    if (iss >> extra) return false;

    if (token.size() > 9 || token.find_first_not_of("0123456789") != string::npos) {
        return false;
    }

    int value = stoi(token);
    if (value < 0 || value > MAX_HOUSES) return false;

    n = value;
    return true;
}

bool parsePoint(const string& line, Point& p) {
    istringstream iss(line);
    double x = 0.0;
    double y = 0.0;
    if (!(iss >> x >> y)) return false;

    // Reject extra trailing tokens on the same line
    string extra;
    if (iss >> extra) return false;

    if (!isfinite(x) || !isfinite(y)) return false;

    p.x = x;
    p.y = y;
    return true;
}

bool readHouseCount(int& n) {
    string line;
    while (true) {
        cout << "Enter the number of houses n (0 to " << MAX_HOUSES << "): " << flush;
        if (!getline(cin, line)) {
            cout << "\nNo input received.\n";
            return false;
        }
        if (parseHouseCount(line, n)) return true;
        cout << "Invalid input. Please enter a whole number between 0 and "
            << MAX_HOUSES << ".\n";
    }
}

bool readPoint(int idx, Point& p) {
    string line;
    while (true) {
        cout << "  " << pointLabel(idx) << " (format: x y): " << flush;
        if (!getline(cin, line)) {
            cout << "\nNo input received.\n";
            return false;
        }
        if (parsePoint(line, p)) return true;
        cout << "  Invalid coordinates. Please enter two real numbers separated by a space (example: 2.5 -4).\n";
    }
}

void printExplanation() {
    cout << "===== Electrification Problem =====\n"
        << "Connects the distribution point (x_0, y_0) and n houses (x_1, y_1) ... (x_n, y_n)\n"
        << "using a Minimum Spanning Tree with Euclidean distances.\n"
        << "- Euclidean distance: sqrt((x_i - x_j)^2 + (y_i - y_j)^2).\n"
        << "- Algorithm: O(V^2) Prim's algorithm (V = n + 1), optimal for complete graphs.\n\n";
}

int main() {
    printExplanation();

    cout << "===== Test 1: Unit square (distribution point + 3 houses) =====\n";
    vector<Point> test1 = {
        {0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}
    };
    solve(test1);

    cout << "\n===== Test 2: Village with 4 houses =====\n";
    vector<Point> test2 = {
        {0.0, 0.0}, {2.0, 0.0}, {2.0, 3.0}, {5.0, 3.0}, {0.0, 4.0}
    };
    solve(test2);

    cout << "\n===== Your input =====\n";
    int n = 0;
    if (!readHouseCount(n)) return 0;

    vector<Point> pts(n + 1);
    cout << "Enter " << (n + 1) << " coordinate pairs (x y), starting with the distribution point:\n";
    for (int i = 0; i <= n; i++) {
        if (!readPoint(i, pts[i])) return 0;
    }

    cout << "\n===== Result for your village =====\n";
    solve(pts);

    return 0;
}

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

const int MAX_HOUSES = 1000;
const double MAX_COORD = 1e6;
const double PI = acos(-1.0);
const double IMPROVEMENT_EPS = 1e-7;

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

struct SteinerSolution {
    bool improved = false;
    Point steinerPoint;
    MSTResult baseMST;
    MSTResult bestMST;
};

double euclideanDistance(const Point& a, const Point& b) {
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    return sqrt(dx * dx + dy * dy);
}

// O(V^2) Prim's algorithm for complete Euclidean graphs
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

double mstCostWithCandidate(const vector<Point>& basePts, const Point& s) {
    vector<Point> augmented = basePts;
    augmented.push_back(s);
    return primDenseMST(augmented).totalWeight;
}

// Exact Fermat-Torricelli point of triangle (A, B, C) if all angles are < 120 degrees
bool fermatPointOfTriangle(const Point& A, const Point& B, const Point& C, Point& out) {
    double a = euclideanDistance(B, C);
    double b = euclideanDistance(A, C);
    double c = euclideanDistance(A, B);
    if (a < 1e-9 || b < 1e-9 || c < 1e-9) return false;

    double cross = (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x);
    double area2 = fabs(cross);
    if (area2 < 1e-9) return false;

    // cos(120 deg) = -0.5; check if any interior angle is >= 120 degrees
    double cosA = (b * b + c * c - a * a) / (2.0 * b * c);
    double cosB = (a * a + c * c - b * b) / (2.0 * a * c);
    double cosC = (a * a + b * b - c * c) / (2.0 * a * b);
    if (cosA <= -0.5 || cosB <= -0.5 || cosC <= -0.5) return false;

    double angleA = acos(max(-1.0, min(1.0, cosA)));
    double angleB = acos(max(-1.0, min(1.0, cosB)));
    double angleC = acos(max(-1.0, min(1.0, cosC)));

    double sA = sin(angleA + PI / 3.0);
    double sB = sin(angleB + PI / 3.0);
    double sC = sin(angleC + PI / 3.0);
    if (fabs(sA) < 1e-12 || fabs(sB) < 1e-12 || fabs(sC) < 1e-12) return false;

    // Exact barycentric coordinates: w_A = a / sin(A + 60 deg)
    double wA = a / sA;
    double wB = b / sB;
    double wC = c / sC;
    double wSum = wA + wB + wC;
    if (fabs(wSum) < 1e-12) return false;

    out.x = (wA * A.x + wB * B.x + wC * C.x) / wSum;
    out.y = (wA * A.y + wB * B.y + wC * C.y) / wSum;
    return isfinite(out.x) && isfinite(out.y);
}

// Alternating MST + Weiszfeld geometric-median refinement + compass coordinate polish
Point refineSteinerCandidate(const vector<Point>& basePts, Point cur, double stepScale) {
    int steinerIdx = (int)basePts.size();
    vector<Point> augmented = basePts;
    augmented.push_back(cur);

    // Phase 1: Alternating tree topology + Weiszfeld geometric median of neighbours
    for (int outer = 0; outer < 15; outer++) {
        augmented[steinerIdx] = cur;
        MSTResult tree = primDenseMST(augmented);

        vector<int> nbrs;
        for (size_t i = 0; i < tree.edges.size(); i++) {
            if (tree.edges[i].u == steinerIdx) nbrs.push_back(tree.edges[i].v);
            else if (tree.edges[i].v == steinerIdx) nbrs.push_back(tree.edges[i].u);
        }
        if (nbrs.size() < 3) break;

        Point prev = cur;
        for (int iter = 0; iter < 40; iter++) {
            double numX = 0.0;
            double numY = 0.0;
            double den = 0.0;
            bool hitVertex = false;

            for (size_t j = 0; j < nbrs.size(); j++) {
                const Point& p = basePts[nbrs[j]];
                double d = euclideanDistance(cur, p);
                if (d < 1e-11) {
                    hitVertex = true;
                    break;
                }
                double inv = 1.0 / d;
                numX += p.x * inv;
                numY += p.y * inv;
                den += inv;
            }
            if (hitVertex || den < 1e-12) break;

            Point nextPt = { numX / den, numY / den };
            if (euclideanDistance(cur, nextPt) < 1e-11) {
                cur = nextPt;
                break;
            }
            cur = nextPt;
        }
        if (euclideanDistance(prev, cur) < 1e-10) break;
    }

    // Phase 2: Pattern-search polish on the true MST objective across 8 directions
    double bestCost = mstCostWithCandidate(basePts, cur);
    double step = stepScale * 0.1;
    const double dirs[8][2] = {
        {1.0, 0.0}, {-1.0, 0.0}, {0.0, 1.0}, {0.0, -1.0},
        {0.70710678, 0.70710678}, {0.70710678, -0.70710678},
        {-0.70710678, 0.70710678}, {-0.70710678, -0.70710678}
    };

    while (step > 1e-9) {
        bool moved = false;
        for (int d = 0; d < 8; d++) {
            Point trial = { cur.x + dirs[d][0] * step, cur.y + dirs[d][1] * step };
            double c = mstCostWithCandidate(basePts, trial);
            if (c + 1e-12 < bestCost) {
                bestCost = c;
                cur = trial;
                moved = true;
            }
        }
        if (!moved) {
            step *= 0.5;
        }
    }

    return cur;
}

// Numerical heuristic for m > 3: generates promising candidate seeds and refines the best 25
SteinerSolution solveOneSteiner(const vector<Point>& pts) {
    SteinerSolution sol;
    sol.baseMST = primDenseMST(pts);
    sol.bestMST = sol.baseMST;

    int m = (int)pts.size();
    // Fewer than 3 points cannot benefit from a Steiner junction point
    if (m < 3) return sol;

    double minX = pts[0].x;
    double maxX = pts[0].x;
    double minY = pts[0].y;
    double maxY = pts[0].y;
    for (int i = 1; i < m; i++) {
        minX = min(minX, pts[i].x);
        maxX = max(maxX, pts[i].x);
        minY = min(minY, pts[i].y);
        maxY = max(maxY, pts[i].y);
    }
    double span = max(maxX - minX, maxY - minY);
    if (span < 1e-9) return sol;

    vector<Point> seeds;

    // 1. Exact Fermat points and centroids of MST-adjacent triples
    vector<vector<int>> adj(m);
    for (size_t i = 0; i < sol.baseMST.edges.size(); i++) {
        int u = sol.baseMST.edges[i].u;
        int v = sol.baseMST.edges[i].v;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }
    for (int center = 0; center < m; center++) {
        for (size_t i = 0; i < adj[center].size(); i++) {
            for (size_t j = i + 1; j < adj[center].size(); j++) {
                int a = adj[center][i];
                int b = adj[center][j];
                Point fp;
                if (fermatPointOfTriangle(pts[center], pts[a], pts[b], fp)) {
                    seeds.push_back(fp);
                }
                seeds.push_back({
                    (pts[center].x + pts[a].x + pts[b].x) / 3.0,
                    (pts[center].y + pts[a].y + pts[b].y) / 3.0
                    });
            }
        }
    }

    // 2. For small/medium villages, also check all triangle Fermat points directly
    if (m <= 35) {
        for (int i = 0; i < m; i++) {
            for (int j = i + 1; j < m; j++) {
                for (int k = j + 1; k < m; k++) {
                    Point fp;
                    if (fermatPointOfTriangle(pts[i], pts[j], pts[k], fp)) {
                        seeds.push_back(fp);
                    }
                }
            }
        }
    }

    // 3. Coarse grid seeds across the bounding box
    const int GRID = 6;
    for (int gx = 1; gx < GRID; gx++) {
        for (int gy = 1; gy < GRID; gy++) {
            double x = minX + (maxX - minX) * gx / (double)GRID;
            double y = minY + (maxY - minY) * gy / (double)GRID;
            seeds.push_back({ x, y });
        }
    }

    struct ScoredSeed {
        double cost = 0.0;
        Point pt;
    };
    vector<ScoredSeed> scored;
    scored.reserve(seeds.size());
    for (size_t i = 0; i < seeds.size(); i++) {
        scored.push_back({ mstCostWithCandidate(pts, seeds[i]), seeds[i] });
    }
    sort(scored.begin(), scored.end(), [](const ScoredSeed& a, const ScoredSeed& b) {
        return a.cost < b.cost;
        });

    size_t limit = min((size_t)25, scored.size());
    double bestWeight = sol.baseMST.totalWeight;
    Point bestPt = pts[0];
    bool found = false;

    for (size_t i = 0; i < limit; i++) {
        Point refined = refineSteinerCandidate(pts, scored[i].pt, span);
        double w = mstCostWithCandidate(pts, refined);
        if (w + IMPROVEMENT_EPS < bestWeight) {
            bestWeight = w;
            bestPt = refined;
            found = true;
        }
    }

    if (found) {
        vector<Point> augmented = pts;
        augmented.push_back(bestPt);
        MSTResult candidateMST = primDenseMST(augmented);

        // Verify the extra point acts as a branching junction (degree >= 3)
        int steinerIdx = m;
        int degree = 0;
        for (size_t i = 0; i < candidateMST.edges.size(); i++) {
            if (candidateMST.edges[i].u == steinerIdx ||
                candidateMST.edges[i].v == steinerIdx) {
                degree++;
            }
        }

        if (degree >= 3 &&
            candidateMST.totalWeight + IMPROVEMENT_EPS < sol.baseMST.totalWeight) {
            sol.improved = true;
            sol.steinerPoint = bestPt;
            sol.bestMST = candidateMST;
        }
    }

    return sol;
}

string pointLabel(int idx, int steinerIdx) {
    if (idx == 0) return "Distribution point (0)";
    if (idx == steinerIdx) return "Additional point (S)";
    return "House " + to_string(idx);
}

void printTree(const vector<Point>& allPts, const MSTResult& tree, int steinerIdx) {
    if (tree.edges.empty()) {
        cout << "  No cables needed.\n";
        cout << "  Total cable length: 0.0000\n";
        return;
    }

    for (size_t i = 0; i < tree.edges.size(); i++) {
        const MSTEdge& e = tree.edges[i];
        cout << "  " << (i + 1) << ". "
            << pointLabel(e.u, steinerIdx)
            << " (" << allPts[e.u].x << ", " << allPts[e.u].y << ")"
            << " -- "
            << pointLabel(e.v, steinerIdx)
            << " (" << allPts[e.v].x << ", " << allPts[e.v].y << ")"
            << "   | length = " << e.weight << "\n";
    }
    cout << "  Total cable length: " << tree.totalWeight << "\n";
}

void solveAndDisplay(const vector<Point>& pts) {
    SteinerSolution sol = solveOneSteiner(pts);
    cout << fixed << setprecision(4);

    cout << "Original MST length (without extra point): "
        << sol.baseMST.totalWeight << "\n";

    if (sol.improved) {
        double saved = sol.baseMST.totalWeight - sol.bestMST.totalWeight;
        cout << "Can we improve by adding an extra distribution/junction point? YES\n";
        cout << "Best additional point found S: ("
            << sol.steinerPoint.x << ", " << sol.steinerPoint.y << ")\n";
        cout << "Cable length saved: " << saved << "\n";
        cout << "Best tree found WITH the additional point:\n";

        vector<Point> augmented = pts;
        augmented.push_back(sol.steinerPoint);
        printTree(augmented, sol.bestMST, (int)pts.size());
    }
    else {
        cout << "Can we improve by adding an extra distribution/junction point? NO\n";
        cout << "Reason: the search found no extra point that shortens the tree.\n";
        cout << "Optimal tree WITHOUT an additional point:\n";
        printTree(pts, sol.baseMST, -1);
    }
}

bool parseHouseCount(const string& line, int& n) {
    istringstream iss(line);
    string token;
    if (!(iss >> token)) return false;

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

    string extra;
    if (iss >> extra) return false;

    if (!isfinite(x) || !isfinite(y) || fabs(x) > MAX_COORD || fabs(y) > MAX_COORD) {
        return false;
    }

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
        cout << "  " << pointLabel(idx, -1) << " (format: x y): " << flush;
        if (!getline(cin, line)) {
            cout << "\nNo input received.\n";
            return false;
        }
        if (parsePoint(line, p)) return true;
        cout << "  Invalid coordinates. Enter two numbers (x y) between -1000000 and 1000000, "
            << "for example: 2.0 3.5\n";
    }
}

void printExplanation() {
    cout << "===== Electrification with One Additional Point (1-Steiner Heuristic) =====\n"
        << "Searches for one auxiliary distribution/junction point S = (x_s, y_s)\n"
        << "that reduces the total Euclidean cable length needed to connect\n"
        << "(x_0, y_0) and houses (x_1, y_1) ... (x_n, y_n).\n"
        << "- YES: the search found a point that makes the tree shorter.\n"
        << "- NO: the search found no such point.\n\n";
}

int main() {
    printExplanation();

    cout << "===== Test 1: Equilateral triangle of side 2 (expects YES) =====\n";
    vector<Point> test1 = {
        {0.0, 0.0}, {2.0, 0.0}, {1.0, sqrt(3.0)}
    };
    solveAndDisplay(test1);

    cout << "\n===== Test 2: Unit square (expects YES) =====\n";
    vector<Point> test2 = {
        {0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}
    };
    solveAndDisplay(test2);

    cout << "\n===== Test 3: Collinear houses along a road (expects NO) =====\n";
    vector<Point> test3 = {
        {0.0, 0.0}, {2.0, 0.0}, {5.0, 0.0}
    };
    solveAndDisplay(test3);

    cout << "\n===== Test 4: Obtuse 120+ degree triangle (expects NO) =====\n";
    vector<Point> test4 = {
        {0.0, 0.0}, {-2.0, 0.2}, {2.0, 0.2}
    };
    solveAndDisplay(test4);

    cout << "\n===== Your input =====\n";
    int n = 0;
    if (!readHouseCount(n)) return 0;

    vector<Point> pts(n + 1);
    cout << "Enter " << (n + 1) << " coordinate pairs (x y), starting with the distribution point:\n";
    for (int i = 0; i <= n; i++) {
        if (!readPoint(i, pts[i])) return 0;
    }

    cout << "\n===== Result for your village =====\n";
    solveAndDisplay(pts);

    return 0;
}

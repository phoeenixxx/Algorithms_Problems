#include <algorithm>
#include <functional>
#include <iostream>
#include <limits>
#include <queue>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace std;

const int MAX_N = 16;  // the graph has 2^(n+1) vertices

struct Edge {
    int to = 0;
    int weight = 0;
};

using Graph = vector<vector<Edge>>;

int vertexOf(int leftMask, bool torchLeft) {
    return 2 * leftMask + (torchLeft ? 1 : 0);
}

Graph buildGraph(const vector<int>& t) {
    int n = (int)t.size();
    int everyone = (1 << n) - 1;
    Graph g(2 << n);

    for (int left = 0; left <= everyone; left++) {
        for (int side = 0; side <= 1; side++) {
            bool torchLeft = (side == 1);
            int withTorch = torchLeft ? left : (everyone ^ left);

            for (int i = 0; i < n; i++) {
                if (!(withTorch & (1 << i))) continue;
                for (int j = i; j < n; j++) {
                    if (!(withTorch & (1 << j))) continue;
                    int moving = (1 << i) | (1 << j);
                    g[vertexOf(left, torchLeft)].push_back(
                        { vertexOf(left ^ moving, !torchLeft), max(t[i], t[j]) });
                }
            }
        }
    }
    return g;
}

vector<int> shortestPath(const Graph& g, int start, int finish, long long& total) {
    vector<long long> dist(g.size(), numeric_limits<long long>::max());
    vector<int> parent(g.size(), -1);
    priority_queue<pair<long long, int>, vector<pair<long long, int>>,
        greater<pair<long long, int>>> pq;

    dist[start] = 0;
    pq.push({ 0, start });

    while (!pq.empty()) {
        long long d = pq.top().first;
        int u = pq.top().second;
        pq.pop();

        if (d > dist[u]) continue;
        if (u == finish) break;

        for (const Edge& e : g[u]) {
            if (d + e.weight < dist[e.to]) {
                dist[e.to] = d + e.weight;
                parent[e.to] = u;
                pq.push({ dist[e.to], e.to });
            }
        }
    }

    total = dist[finish];
    vector<int> path;
    for (int v = finish; v != -1; v = parent[v]) {
        path.push_back(v);
    }
    reverse(path.begin(), path.end());
    return path;
}

string position(int leftMask, int n) {
    string left, right;
    for (int i = 0; i < n; i++) {
        char name = char('A' + i);
        if (leftMask & (1 << i)) {
            left += string(1, name) + " ";
        }
        else {
            right += string(" ") + name;
        }
    }
    return left + "-" + right;
}

void solve(const vector<int>& t) {
    int n = (int)t.size();
    Graph g = buildGraph(t);

    long long total = 0;
    vector<int> path = shortestPath(g, vertexOf((1 << n) - 1, true),
        vertexOf(0, false), total);

    cout << "Positions:\n";
    for (int v : path) {
        cout << "  " << position(v / 2, n) << "\n";
    }
    cout << "Minimum time: " << total << "\n";
}

void printTimes(const vector<int>& t) {
    for (size_t i = 0; i < t.size(); i++) {
        cout << (i > 0 ? " " : "") << t[i];
    }
    cout << "\n";
}

bool parseTimes(const string& line, vector<int>& t) {
    t.clear();
    istringstream words(line);
    string word;

    while (words >> word) {
        if (word.size() > 9 || word.find_first_not_of("0123456789") != string::npos) {
            return false;
        }
        int value = stoi(word);
        if (value == 0) return false;
        t.push_back(value);
    }
    return !t.empty() && (int)t.size() <= MAX_N;
}

void printExplanation() {
    cout << "===== Torch and Bridge Problem =====\n"
        << "Solved as a shortest path in a configuration graph.\n\n"
        << "Example: A = 1, B = 2, C = 5, D = 8 minutes.\n"
        << "- First method (17 min): A escorts everyone, so C and D cross separately\n"
        << "  and both of their times (5 + 8) are paid.\n"
        << "- Second method (15 min): C and D cross together, so C's time is included\n"
        << "  in D's 8 minutes. To make this possible, A and B cross first and B waits\n"
        << "  on the far bank to bring the torch back. The net saving is 2 minutes.\n"
        << "- Alternative 15-minute route:\n"
        << "  A and B cross (2), B returns (2), C and D cross (8),\n"
        << "  A returns (1), A and B cross (2).\n"
        << "- Size limit: n people give 2^(n+1) configurations (vertices) and the number\n"
        << "  of edges grows roughly as n^2 * 2^n. Therefore n is limited to MAX_N = "
        << MAX_N << " (131,072 vertices).\n\n";
}

int main() {
    printExplanation();

    vector<vector<int>> tests = {
        {1, 2, 5, 8},
        {1, 2, 5, 10},
        {1, 2, 3}
    };

    for (size_t k = 0; k < tests.size(); k++) {
        cout << "===== Test " << k + 1 << " =====\n";
        cout << "Input: ";
        printTimes(tests[k]);
        solve(tests[k]);
        cout << "\n";
    }

    cout << "===== Your input =====\n";
    vector<int> t;
    string line;

    while (true) {
        cout << "Enter the crossing times on one line (example: 2 3 7 9): " << flush;
        if (!getline(cin, line)) {
            cout << "\nNo input received.\n";
            return 0;
        }
        if (parseTimes(line, t)) break;
        cout << "Please enter between 1 and " << MAX_N << " natural numbers.\n";
    }

    solve(t);
    return 0;
}

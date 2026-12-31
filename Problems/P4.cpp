#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

const int MAX_CURRENCIES = 200;
const double MIN_RATE = 1e-9;
const double MAX_RATE = 1e9;
const double RELAX_EPS = 1e-12;
const double PROFIT_EPS = 1e-12;

struct DirectedEdge {
    int u = 0;
    int v = 0;
    double weight = 0.0;
};

struct ArbitrageResult {
    bool found = false;
    vector<int> cycle;
    double factor = 1.0;
};

ArbitrageResult detectArbitrage(int n, const vector<vector<double>>& rate) {
    ArbitrageResult res;
    if (n < 2) return res;

    vector<DirectedEdge> edges;
    edges.reserve(n * (n - 1));
    for (int u = 0; u < n; u++) {
        for (int v = 0; v < n; v++) {
            if (u == v) continue;
            // Hint: weight = ln(1 / r(u, v)) = -ln(r(u, v))
            edges.push_back({ u, v, log(1.0 / rate[u][v]) });
        }
    }

    // Starting with dist = 0 for all vertices acts as a virtual super-source
    vector<double> dist(n, 0.0);
    vector<int> parent(n, -1);
    int lastUpdated = -1;

    for (int step = 0; step < n; step++) {
        lastUpdated = -1;
        for (size_t i = 0; i < edges.size(); i++) {
            const DirectedEdge& e = edges[i];
            if (dist[e.u] + e.weight < dist[e.v] - RELAX_EPS) {
                dist[e.v] = dist[e.u] + e.weight;
                parent[e.v] = e.u;
                lastUpdated = e.v;
            }
        }
        if (lastUpdated == -1) break;
    }

    if (lastUpdated == -1) return res;

    // Walk back n steps so cur lies inside the negative cycle
    int cur = lastUpdated;
    for (int i = 0; i < n; i++) {
        cur = parent.at(cur);
    }

    vector<int> cycle;
    int v = cur;
    do {
        cycle.push_back(v);
        v = parent.at(v);
    } while (v != cur);
    cycle.push_back(cur);

    // Parent pointers trace backward, so reverse to obtain the forward trading order
    reverse(cycle.begin(), cycle.end());

    // Multiply original rates to confirm genuine profit (guards against float noise)
    double product = 1.0;
    for (size_t i = 0; i + 1 < cycle.size(); i++) {
        product *= rate[cycle[i]][cycle[i + 1]];
    }

    if (product > 1.0 + PROFIT_EPS) {
        res.found = true;
        res.cycle = cycle;
        res.factor = product;
    }
    return res;
}

void solveAndDisplay(const vector<string>& names, const vector<vector<double>>& rate) {
    int n = (int)names.size();
    ArbitrageResult res = detectArbitrage(n, rate);

    if (!res.found) {
        cout << "Output: 0\n";
        cout << "Explanation: No arbitrage cycle exists (every closed trade chain returns <= 1 unit).\n";
        return;
    }

    cout << "Output: ";
    for (size_t i = 0; i < res.cycle.size(); i++) {
        cout << (i > 0 ? " " : "") << names[res.cycle[i]];
    }
    cout << "\n";

    cout << fixed << setprecision(6);
    cout << "Step-by-step trace starting with 1.000000 " << names[res.cycle[0]] << ":\n";
    double amount = 1.0;
    for (size_t i = 0; i + 1 < res.cycle.size(); i++) {
        int u = res.cycle[i];
        int v = res.cycle[i + 1];
        double nextAmount = amount * rate[u][v];
        cout << "  " << amount << " " << names[u]
            << " -> " << nextAmount << " " << names[v]
            << "   (rate " << rate[u][v] << ")\n";
        amount = nextAmount;
    }
    cout << "Final amount: " << res.factor << " " << names[res.cycle[0]]
        << " (net gain: +" << (res.factor - 1.0) * 100.0 << "%)\n";
}

bool parseCurrencyCount(const string& line, int& n) {
    istringstream iss(line);
    string token, extra;
    if (!(iss >> token) || (iss >> extra)) return false;

    if (token.size() > 9 || token.find_first_not_of("0123456789") != string::npos) {
        return false;
    }

    int value = stoi(token);
    if (value < 2 || value > MAX_CURRENCIES) return false;

    n = value;
    return true;
}

bool parseRatePair(const string& line, double& rForward, double& rBackward) {
    istringstream iss(line);
    double a = 0.0;
    double b = 0.0;
    string extra;
    if (!(iss >> a >> b) || (iss >> extra)) return false;

    if (!isfinite(a) || !isfinite(b)) return false;
    if (a < MIN_RATE || a > MAX_RATE || b < MIN_RATE || b > MAX_RATE) return false;

    rForward = a;
    rBackward = b;
    return true;
}

bool readCurrencyCount(int& n) {
    string line;
    while (true) {
        cout << "Enter number of currencies n (2 to " << MAX_CURRENCIES << "): " << flush;
        if (!getline(cin, line)) {
            cout << "\nNo input received.\n";
            return false;
        }
        if (parseCurrencyCount(line, n)) return true;
        cout << "Invalid input. Please enter a whole number between 2 and "
            << MAX_CURRENCIES << ".\n";
    }
}

bool readCurrencyNames(int n, vector<string>& names) {
    names.clear();
    string line;
    while ((int)names.size() < n) {
        cout << "Name of currency " << names.size() + 1 << " of " << n
            << " (example: USD): " << flush;
        if (!getline(cin, line)) {
            cout << "\nNo input received.\n";
            return false;
        }
        istringstream iss(line);
        string word, extra;
        if (!(iss >> word) || (iss >> extra)) {
            cout << "Enter one name without spaces.\n";
            continue;
        }
        if (find(names.begin(), names.end(), word) != names.end()) {
            cout << word << " was already entered. Use a different name.\n";
            continue;
        }
        names.push_back(word);
    }
    return true;
}

bool readAllRates(const vector<string>& names, vector<vector<double>>& rate) {
    int n = (int)names.size();
    rate.assign(n, vector<double>(n, 1.0));

    cout << "\nFor each pair, type two rates separated by a space (example: 0.92 1.08).\n"
        << "r(A, B) is how many units of B you get for 1 unit of A.\n";

    string line;
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            while (true) {
                cout << "  Rates r(" << names[i] << ", " << names[j] << ") and r("
                    << names[j] << ", " << names[i] << "): " << flush;
                if (!getline(cin, line)) {
                    cout << "\nNo input received.\n";
                    return false;
                }
                double rIJ = 0.0;
                double rJI = 0.0;
                if (parseRatePair(line, rIJ, rJI)) {
                    rate[i][j] = rIJ;
                    rate[j][i] = rJI;
                    break;
                }
                cout << "  Invalid rates. Enter two positive real numbers between "
                    << "1e-9 and 1e9 (example: 0.92 1.08).\n";
            }
        }
    }
    return true;
}

void printExplanation() {
    cout << "===== Currency Exchange (Arbitrage Detection) =====\n"
        << "Checks whether a cyclic chain x_1 -> x_2 -> ... -> x_k -> x_1 yields > 1 unit.\n"
        << "- Graph transformation: edge weight w(u, v) = ln(1 / r(u, v)) = -ln(r(u, v)).\n"
        << "- Why logarithms: ln turns a product greater than 1 into a sum less than 0,\n"
        << "  which Bellman-Ford detects as a negative-weight cycle.\n"
        << "- Algorithm: Bellman-Ford in O(V * E) = O(n^3) time on the complete digraph.\n"
        << "- Output: winning currency sequence x_1 ... x_k x_1, or 0 if none exists.\n\n";
}

int main() {
    printExplanation();

    cout << "===== Test 1: 3 currencies WITH arbitrage (USD, EUR, GEL) =====\n";
    vector<string> names1 = { "USD", "EUR", "GEL" };
    // 1 USD -> 0.95 EUR -> 2.90 * 0.95 = 2.755 GEL -> 2.755 * 0.37 = 1.01935 USD
    vector<vector<double>> rate1 = {
        { 1.0,  0.95, 2.70 },
        { 1.05, 1.0,  2.90 },
        { 0.37, 0.34, 1.0  }
    };
    solveAndDisplay(names1, rate1);

    cout << "\n===== Test 2: 3 currencies WITHOUT arbitrage (consistent market) =====\n";
    vector<string> names2 = { "1", "2", "3" };
    // Consistent rates with small bid-ask spread (all cycles <= 1)
    vector<vector<double>> rate2 = {
        { 1.0,  0.90, 2.50 },
        { 1.10, 1.0,  2.75 },
        { 0.39, 0.36, 1.0  }
    };
    solveAndDisplay(names2, rate2);

    cout << "\n===== Test 3: 2-currency direct arbitrage =====\n";
    vector<string> names3 = { "1", "2" };
    // 1 -> 2 at 0.95, 2 -> 1 at 1.08 => product = 1.026 > 1
    vector<vector<double>> rate3 = {
        { 1.0,  0.95 },
        { 1.08, 1.0  }
    };
    solveAndDisplay(names3, rate3);

    cout << "\n===== Your input =====\n";
    int n = 0;
    if (!readCurrencyCount(n)) return 0;

    vector<string> userNames;
    if (!readCurrencyNames(n, userNames)) return 0;

    vector<vector<double>> userRate;
    if (!readAllRates(userNames, userRate)) return 0;

    cout << "\n===== Result =====\n";
    solveAndDisplay(userNames, userRate);

    return 0;
}

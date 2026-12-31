#include <exception>
#include <iostream>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace std;

const int MAX_COURSES = 100000;
const int MAX_PREREQUISITES = 200000;

class CourseGraph {
private:
    int n;
    int edgeCount;
    vector<string> names;
    unordered_map<string, int> nameToId;
    vector<unordered_set<int>> adj;
    vector<int> inDeg;

    static int checkedSize(size_t size) {
        if (size < 1 || size > static_cast<size_t>(MAX_COURSES)) {
            throw invalid_argument("Number of courses must be between 1 and MAX_COURSES");
        }
        return static_cast<int>(size);
    }

public:
    // Courses are indexed 1..n (index 0 is unused)
    explicit CourseGraph(const vector<string>& courseNames)
        : n(checkedSize(courseNames.size())),
          edgeCount(0),
          names(n + 1),
          adj(n + 1),
          inDeg(n + 1, 0) {
        for (int i = 1; i <= n; i++) {
            names[i] = courseNames[i - 1];
            if (!nameToId.emplace(names[i], i).second) {
                throw invalid_argument("Duplicate course name: " + names[i]);
            }
        }
    }

    int size() const { return n; }
    int edges() const { return edgeCount; }
    const string& name(int id) const { return names.at(id); }
    int inDegree(int id) const { return inDeg.at(id); }
    const unordered_set<int>& dependents(int id) const { return adj.at(id); }

    bool hasCourse(const string& courseName) const {
        return nameToId.count(courseName) > 0;
    }

    // Adds directed edge prereq -> course in O(1) expected time (ignores duplicates)
    bool addPrerequisite(const string& prereqName, const string& courseName) {
        if (!hasCourse(prereqName) || !hasCourse(courseName)) {
            return false;
        }
        int u = nameToId.at(prereqName);
        int v = nameToId.at(courseName);

        if (adj[u].count(v) > 0) {
            return true;
        }
        if (edgeCount >= MAX_PREREQUISITES) {
            return false;
        }

        adj[u].insert(v);
        inDeg[v]++;
        edgeCount++;
        return true;
    }
};

struct CoursePlanResult {
    bool possible = false;
    vector<int> order;
    string reason;
};

// Kahn's algorithm (iterative topological sort): O(V + E) expected
CoursePlanResult buildCoursePlan(const CourseGraph& g) {
    CoursePlanResult res;
    int n = g.size();

    vector<int> deg(n + 1, 0);
    queue<int> ready;

    for (int i = 1; i <= n; i++) {
        deg[i] = g.inDegree(i);
        if (deg[i] == 0) {
            ready.push(i);
        }
    }

    while (!ready.empty()) {
        int u = ready.front();
        ready.pop();
        res.order.push_back(u);

        for (int v : g.dependents(u)) {
            deg[v]--;
            if (deg[v] == 0) {
                ready.push(v);
            }
        }
    }

    if (static_cast<int>(res.order.size()) != n) {
        res.order.clear();
        res.possible = false;
        res.reason = "A circular prerequisite dependency (cycle) makes it impossible to complete all courses.";
        return res;
    }

    res.possible = true;
    res.reason = "Valid topological order found for all courses.";
    return res;
}

// Strict assignment output: prints only the sequence of courses or 0
void printAssignmentOutput(const CourseGraph& g, const CoursePlanResult& res) {
    if (!res.possible) {
        cout << "0\n";
        return;
    }

    for (size_t i = 0; i < res.order.size(); i++) {
        cout << (i > 0 ? ", " : "") << g.name(res.order[i]);
    }
    cout << "\n";
}

// Descriptive demonstration output
void solve(const CourseGraph& g) {
    CoursePlanResult res = buildCoursePlan(g);

    if (!res.possible) {
        cout << "Answer:   No valid course plan exists.\n";
        cout << "Reason:   " << res.reason << "\n";
        cout << "Output:   0\n";
        return;
    }

    cout << "Answer:   Valid plan for " << res.order.size() << " course(s).\n";
    cout << "Plan:     ";
    for (size_t i = 0; i < res.order.size(); i++) {
        cout << (i > 0 ? " -> " : "") << g.name(res.order[i]);
    }
    cout << "\nOutput:   ";
    printAssignmentOutput(g, res);
}

bool parseCourseCount(const string& line, int& n) {
    istringstream iss(line);
    string token, extra;
    if (!(iss >> token) || (iss >> extra)) return false;

    if (token.size() > 9 || token.find_first_not_of("0123456789") != string::npos) {
        return false;
    }

    int value = 0;
    try {
        value = stoi(token);
    } catch (const exception&) {
        return false;
    }

    if (value < 1 || value > MAX_COURSES) return false;
    n = value;
    return true;
}

bool readCourseCount(int& n) {
    string line;
    while (true) {
        cout << "Enter number of courses n (1 to " << MAX_COURSES << "): " << flush;
        if (!getline(cin, line)) {
            cout << "\nNo input received.\n";
            return false;
        }
        if (parseCourseCount(line, n)) return true;
        cout << "Invalid input. Please enter a whole number from 1 to "
             << MAX_COURSES << ".\n";
    }
}

bool readCourseNames(int n, vector<string>& names) {
    names.clear();
    unordered_set<string> seen;
    string line;

    while (static_cast<int>(names.size()) < n) {
        cout << "  Name of course " << (names.size() + 1) << " of " << n
             << " (example: CS101): " << flush;
        if (!getline(cin, line)) {
            cout << "\nNo input received.\n";
            return false;
        }
        istringstream iss(line);
        string word, extra;
        if (!(iss >> word) || (iss >> extra)) {
            cout << "  Enter a single course name without spaces.\n";
            continue;
        }
        if (!seen.insert(word).second) {
            cout << "  " << word << " was already entered. Use a different name.\n";
            continue;
        }
        names.push_back(word);
    }
    return true;
}

bool readPrerequisites(CourseGraph& g, const vector<string>& names) {
    cout << "\nEnter prerequisites for each course separated by spaces.\n"
         << "(Press Enter on an empty line if the course has no prerequisites.)\n";

    string line;
    for (size_t i = 0; i < names.size(); i++) {
        const string& course = names[i];
        while (true) {
            cout << "  Prerequisites for " << course << ": " << flush;
            if (!getline(cin, line)) {
                cout << "\nNo input received.\n";
                return false;
            }

            istringstream iss(line);
            string prereq;
            vector<string> prereqs;
            bool allValid = true;

            while (iss >> prereq) {
                if (!g.hasCourse(prereq)) {
                    cout << "  Unknown course \"" << prereq
                         << "\". Please enter only names from your course list.\n";
                    allValid = false;
                    break;
                }
                prereqs.push_back(prereq);
            }

            if (allValid) {
                bool addedAll = true;
                for (size_t j = 0; j < prereqs.size(); j++) {
                    if (!g.addPrerequisite(prereqs[j], course)) {
                        cout << "  Maximum prerequisite limit (" << MAX_PREREQUISITES << ") reached.\n";
                        addedAll = false;
                        break;
                    }
                }
                if (addedAll) break;
                return false;
            }
        }
    }
    return true;
}

void printExplanation() {
    cout << "===== Course Plan Problem (Topological Sort) =====\n"
         << "Builds a valid sequence of classes respecting all prerequisites.\n"
         << "- Graph model: directed edge u -> v means u is a prerequisite of v.\n"
         << "- Algorithm: Kahn's algorithm (iterative BFS topological sort) in O(V + E).\n"
         << "- Cycle check: if prerequisites form a cycle, no valid plan exists (outputs 0).\n\n";
}

int main() {
    printExplanation();

    // Test 1: Standard CS curriculum DAG
    vector<string> c1 = { "Math1", "CS101", "DS", "Systems", "Alg", "AI" };
    CourseGraph g1(c1);
    g1.addPrerequisite("CS101", "DS");
    g1.addPrerequisite("CS101", "Systems");
    g1.addPrerequisite("Math1", "Alg");
    g1.addPrerequisite("DS", "Alg");
    g1.addPrerequisite("Alg", "AI");
    cout << "===== Test 1: Standard CS curriculum (expects valid plan) =====\n";
    solve(g1);

    // Test 2: Circular dependency (A -> B -> C -> A) -> impossible (0)
    vector<string> c2 = { "A", "B", "C" };
    CourseGraph g2(c2);
    g2.addPrerequisite("A", "B");
    g2.addPrerequisite("B", "C");
    g2.addPrerequisite("C", "A");
    cout << "\n===== Test 2: Circular prerequisites A -> B -> C -> A (expects 0) =====\n";
    solve(g2);

    // Test 3: Self-prerequisite (Phys1 requires Phys1) -> impossible (0)
    vector<string> c3 = { "Phys1", "Phys2" };
    CourseGraph g3(c3);
    g3.addPrerequisite("Phys1", "Phys1");
    g3.addPrerequisite("Phys1", "Phys2");
    cout << "\n===== Test 3: Self-prerequisite (expects 0) =====\n";
    solve(g3);

    // Test 4: Independent courses with no prerequisites
    vector<string> c4 = { "Art", "History", "Music" };
    CourseGraph g4(c4);
    cout << "\n===== Test 4: No prerequisites (expects all courses in order) =====\n";
    solve(g4);

    // Test 5: Duplicate prerequisite edge (Math -> AI added twice)
    vector<string> c5 = { "Math", "Physics", "AI" };
    CourseGraph g5(c5);
    g5.addPrerequisite("Math", "AI");
    g5.addPrerequisite("Math", "AI");
    g5.addPrerequisite("Physics", "AI");
    cout << "\n===== Test 5: Duplicate prerequisite edge (expects Math & Physics before AI) =====\n";
    solve(g5);

    // Test 6: Disconnected DAG (separate chains A -> B, C -> D, and isolated E)
    vector<string> c6 = { "A", "B", "C", "D", "E" };
    CourseGraph g6(c6);
    g6.addPrerequisite("A", "B");
    g6.addPrerequisite("C", "D");
    cout << "\n===== Test 6: Disconnected DAG (expects valid plan with A before B and C before D) =====\n";
    solve(g6);

    cout << "\n===== Your input =====\n";
    int n = 0;
    if (!readCourseCount(n)) return 0;

    vector<string> userNames;
    if (!readCourseNames(n, userNames)) return 0;

    CourseGraph userGraph(userNames);
    if (!readPrerequisites(userGraph, userNames)) return 0;

    cout << "\n===== Result =====\n";
    solve(userGraph);

    return 0;
}


#include <bits/stdc++.h>
using namespace std;

struct Node {
    string op;
    int left = -1, right = -1;
    vector<string> labels;
};

vector<Node> dag;
map<string, int> valueNode;
map<string, int> expressionNode;
map<int, string> representative;
vector<string> optimized;

int commonCount = 0;
int originalArithmetic = 0;
int optimizedArithmetic = 0;

// Create a leaf node for a variable or constant
int getNode(string name) {
    if (valueNode.count(name))
        return valueNode[name];

    Node node;
    node.op = "leaf";
    node.labels.push_back(name);

    dag.push_back(node);
    int id = dag.size() - 1;

    valueNode[name] = id;
    representative[id] = name;

    return id;
}

// Add a label to a DAG node
void addLabel(int id, string name) {
    dag[id].labels.push_back(name);
    valueNode[name] = id;
}

int main() {
    int n;
    cout << "Enter number of statements: ";
    cin >> n;
    cin.ignore();

    cout << "Enter three-address code:\n";

    vector<string> original;
    set<string> assigned;
    set<string> usedAsInput;

    for (int i = 0; i < n; i++) {
        string line;
        getline(cin, line);
        original.push_back(line);
    }

    // Build DAG and generate optimized TAC
    for (string line : original) {
        string lhs, eq, a, op, b;
        stringstream ss(line);

        ss >> lhs >> eq >> a;

        bool binary = bool(ss >> op);

        if (lhs.empty() || eq != "=" || a.empty() ||
            (binary && !(ss >> b))) {
            cout << "Invalid three-address instruction.\n";
            return 1;
        }

        // This implementation handles single-assignment blocks.
        if (assigned.count(lhs) || usedAsInput.count(lhs)) {
            cout << "Unsupported reassignment of variable: "
                 << lhs << "\n";
            return 1;
        }

        if (!assigned.count(a))
            usedAsInput.insert(a);

        if (binary && !assigned.count(b))
            usedAsInput.insert(b);

        int left = getNode(a);

        // Handle copy assignment: x = y
        if (!binary) {
            addLabel(left, lhs);

            if (lhs != representative[left])
                optimized.push_back(lhs + " = " +
                                    representative[left]);

            assigned.insert(lhs);
            continue;
        }

        originalArithmetic++;

        int right = getNode(b);

        int l = left, r = right;

        // Canonical form for commutative operators
        if (op == "+" || op == "*") {
            if (l > r)
                swap(l, r);
        }

        string key = op + ":" + to_string(l) +
                     ":" + to_string(r);

        // Detect common subexpression
        if (expressionNode.count(key)) {
            int id = expressionNode[key];
            commonCount++;

            cout << "Common subexpression detected: "
                 << a << " " << op << " " << b << "\n";

            addLabel(id, lhs);

            // Reuse the previously calculated result
            optimized.push_back(
                lhs + " = " + representative[id]
            );
        }
        else {
            // Create new operator node
            Node node;
            node.op = op;
            node.left = l;
            node.right = r;

            dag.push_back(node);
            int id = dag.size() - 1;

            expressionNode[key] = id;
            representative[id] = lhs;
            addLabel(id, lhs);

            // Generate TAC without extra temporaries
            optimized.push_back(
                lhs + " = " + representative[left] +
                " " + op + " " + representative[right]
            );

            optimizedArithmetic++;
        }

        assigned.insert(lhs);
    }

    // Display DAG
    cout << "\n===== DAG REPRESENTATION =====\n";

    for (int i = 0; i < (int)dag.size(); i++) {
        cout << "Node " << i << ": ";

        if (dag[i].op == "leaf") {
            cout << "Leaf";
        }
        else {
            cout << dag[i].op
                 << " (Node " << dag[i].left
                 << ", Node " << dag[i].right << ")";
        }

        cout << " Labels: ";

        for (string label : dag[i].labels)
            cout << label << " ";

        cout << "\n";
    }

    // Display optimized code
    cout << "\n===== OPTIMIZED CODE =====\n";

    for (string line : optimized)
        cout << line << "\n";

    // Optimization statistics
    cout << "\n===== OPTIMIZATION RESULT =====\n";

    cout << "Original instructions: " << n << "\n";
    cout << "Optimized instructions: "
         << optimized.size() << "\n";

    cout << "Original arithmetic operations: "
         << originalArithmetic << "\n";

    cout << "Optimized arithmetic operations: "
         << optimizedArithmetic << "\n";

    cout << "Common subexpressions found: "
         << commonCount << "\n";

    cout << "Redundant computations eliminated: "
         << originalArithmetic - optimizedArithmetic << "\n";

    cout << "Instructions reduced: "
         << n - (int)optimized.size() << "\n";

    cout << "\nDAG optimization completed successfully.\n";

    return 0;
}

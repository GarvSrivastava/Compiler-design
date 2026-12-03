
#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <sstream>
#include <cctype>
#include <algorithm>
using namespace std;

struct BasicBlock {
    int id;
    vector<string> statements;
    vector<int> successors;
};

string trim(string s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

string lower(string s) {
    transform(s.begin(), s.end(), s.begin(),
              [](unsigned char c) { return tolower(c); });
    return s;
}

bool isIdentifierChar(char c) {
    return isalnum(static_cast<unsigned char>(c)) || c == '_';
}

string getGotoTarget(const string &s) {
    string text = lower(s);
    size_t pos = text.find("goto");
    if (pos == string::npos) return "";

    pos += 4;
    while (pos < s.size() && isspace(static_cast<unsigned char>(s[pos])))
        pos++;

    size_t start = pos;
    while (pos < s.size() && isIdentifierChar(s[pos]))
        pos++;

    return s.substr(start, pos - start);
}

bool isConditionalJump(const string &s) {
    string text = lower(trim(s));
    return text.rfind("if ", 0) == 0 &&
           text.find("goto") != string::npos;
}

bool isUnconditionalJump(const string &s) {
    string text = lower(trim(s));
    return text.rfind("goto ", 0) == 0;
}

bool isTerminator(const string &s) {
    string text = lower(trim(s));
    return text.rfind("return", 0) == 0 ||
           text == "stop" ||
           text == "halt" ||
           text == "exit";
}

void addEdge(BasicBlock &block, int target) {
    if (find(block.successors.begin(), block.successors.end(), target)
        == block.successors.end()) {
        block.successors.push_back(target);
    }
}

int main() {
    int n;
    cout << "===== CONTROL FLOW GRAPH GENERATOR =====\n";
    cout << "Enter number of three-address code statements: ";
    if (!(cin >> n) || n <= 0) {
        cout << "Invalid number of statements.\n";
        return 1;
    }

    cin.ignore(10000, '\n');

    vector<string> code;
    map<string, int> labelIndex;
    vector<string> pendingLabels;

    cout << "\nEnter statements one per line.\n";
    cout << "Use labels like L1: x = a + b\n";
    cout << "Use jumps like if x < 10 goto L1 or goto L2\n\n";

    for (int i = 0; i < n; i++) {
        string line;
        getline(cin, line);
        line = trim(line);

        if (line.empty()) {
            cout << "Empty statement. Please enter a statement.\n";
            i--;
            continue;
        }

        size_t colon = line.find(':');

        if (colon != string::npos) {
            string label = trim(line.substr(0, colon));
            bool validLabel = !label.empty() &&
                all_of(label.begin(), label.end(), isIdentifierChar);

            if (!validLabel) {
                cout << "Invalid label: " << label << "\n";
                return 1;
            }

            pendingLabels.push_back(label);
            line = trim(line.substr(colon + 1));
        }

        if (line.empty()) continue;

        int index = static_cast<int>(code.size());

        for (const string &label : pendingLabels) {
            if (labelIndex.count(label)) {
                cout << "Duplicate label: " << label << "\n";
                return 1;
            }
            labelIndex[label] = index;
        }
        pendingLabels.clear();

        code.push_back(line);
    }

    if (!pendingLabels.empty()) {
        cout << "Error: A label has no following statement.\n";
        return 1;
    }

    if (code.empty()) {
        cout << "No executable statements were entered.\n";
        return 1;
    }

    set<int> leaders;
    leaders.insert(0);

    for (int i = 0; i < static_cast<int>(code.size()); i++) {
        string target;

        if (isConditionalJump(code[i]) ||
            isUnconditionalJump(code[i])) {
            target = getGotoTarget(code[i]);

            if (target.empty()) {
                cout << "Invalid jump statement: " << code[i] << "\n";
                return 1;
            }

            if (i + 1 < static_cast<int>(code.size()))
                leaders.insert(i + 1);

            if (!labelIndex.count(target)) {
                cout << "Error: Undefined label '" << target << "'.\n";
                return 1;
            }

            leaders.insert(labelIndex[target]);
        }
    }

    vector<int> leaderList(leaders.begin(), leaders.end());
    vector<BasicBlock> blocks;
    vector<int> statementToBlock(code.size(), -1);

    for (int i = 0; i < static_cast<int>(leaderList.size()); i++) {
        int start = leaderList[i];
        int end = (i + 1 < static_cast<int>(leaderList.size()))
                    ? leaderList[i + 1] - 1
                    : static_cast<int>(code.size()) - 1;

        BasicBlock block;
        block.id = i + 1;

        for (int j = start; j <= end; j++) {
            block.statements.push_back(code[j]);
            statementToBlock[j] = block.id;
        }

        blocks.push_back(block);
    }

    cout << "\n========== IDENTIFIED LEADERS ==========\n";
    for (int leader : leaderList) {
        cout << "Statement " << leader + 1 << ": " << code[leader] << "\n";
    }

    cout << "\n========== BASIC BLOCKS ==========\n";
    for (const BasicBlock &block : blocks) {
        cout << "\nB" << block.id << ":\n";
        for (const string &statement : block.statements)
            cout << "    " << statement << "\n";
    }

    for (int i = 0; i < static_cast<int>(blocks.size()); i++) {
        string last = trim(blocks[i].statements.back());
        int lastIndex = leaderList[i] +
                        static_cast<int>(blocks[i].statements.size()) - 1;

        if (isConditionalJump(last)) {
            string target = getGotoTarget(last);
            addEdge(blocks[i],
                    statementToBlock[labelIndex[target]]);

            if (lastIndex + 1 < static_cast<int>(code.size()))
                addEdge(blocks[i], statementToBlock[lastIndex + 1]);

        } else if (isUnconditionalJump(last)) {
            string target = getGotoTarget(last);
            addEdge(blocks[i],
                    statementToBlock[labelIndex[target]]);

        } else if (!isTerminator(last)) {
            if (i + 1 < static_cast<int>(blocks.size()))
                addEdge(blocks[i], blocks[i + 1].id);
        }
    }

    cout << "\n========== CONTROL FLOW GRAPH ==========\n";
    cout << "Basic block connections (edges):\n";

    for (const BasicBlock &block : blocks) {
        cout << "B" << block.id << " -> ";

        if (block.successors.empty()) {
            cout << "No successor";
        } else {
            for (int i = 0; i < static_cast<int>(block.successors.size()); i++) {
                if (i) cout << ", ";
                cout << "B" << block.successors[i];
            }
        }
        cout << "\n";
    }

    cout << "\n========== GRAPHVIZ REPRESENTATION ==========\n";
    cout << "digraph CFG {\n";
    cout << "    rankdir=TB;\n";
    cout << "    node [shape=box];\n";

    for (const BasicBlock &block : blocks) {
        string label = "B" + to_string(block.id) + "\\n";
        for (size_t i = 0; i < block.statements.size(); i++) {
            if (i) label += "\\n";
            for (char c : block.statements[i]) {
                if (c == '"') label += "\\\"";
                else if (c == '\\') label += "\\\\";
                else label += c;
            }
        }
        cout << "    B" << block.id << " [label=\"" << label << "\"];\n";
    }

    for (const BasicBlock &block : blocks) {
        for (int target : block.successors)
            cout << "    B" << block.id << " -> B" << target << ";\n";
    }

    cout << "}\n";
    cout << "\nResult: CFG generated successfully.\n";

    return 0;
}



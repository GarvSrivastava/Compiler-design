#include <iostream>
#include <map>
#include <set>
#include <vector>
#include <stack>
#include <string>

using namespace std;

map<char, vector<string>> grammar;
map<char, set<char>> FIRST, FOLLOW;
map<char, map<char, string>> parsingTable;
set<char> nonTerminals;
char startSymbol;

// Check whether symbol is a non-terminal
bool isNonTerminal(char c) {
    return nonTerminals.count(c);
}

// FIRST of a string
set<char> firstOfString(string s) {
    set<char> result;

    if (s.empty()) {
        result.insert('#');
        return result;
    }

    bool allEpsilon = true;

    for (char symbol : s) {

        if (!isNonTerminal(symbol)) {
            result.insert(symbol);
            allEpsilon = false;
            break;
        }

        for (char x : FIRST[symbol]) {
            if (x != '#')
                result.insert(x);
        }

        if (FIRST[symbol].count('#') == 0) {
            allEpsilon = false;
            break;
        }
    }

    if (allEpsilon)
        result.insert('#');

    return result;
}

// Calculate FIRST
void calculateFirst() {

    bool changed = true;

    while (changed) {
        changed = false;

        for (auto &rule : grammar) {

            char A = rule.first;

            for (string production : rule.second) {

                set<char> temp = firstOfString(production);

                for (char x : temp) {

                    if (FIRST[A].insert(x).second)
                        changed = true;
                }
            }
        }
    }
}

// Calculate FOLLOW
void calculateFollow() {

    FOLLOW[startSymbol].insert('$');

    bool changed = true;

    while (changed) {

        changed = false;

        for (auto &rule : grammar) {

            char A = rule.first;

            for (string production : rule.second) {

                for (int i = 0; i < production.length(); i++) {

                    char B = production[i];

                    if (!isNonTerminal(B))
                        continue;

                    string beta = production.substr(i + 1);

                    set<char> firstBeta = firstOfString(beta);

                    for (char x : firstBeta) {

                        if (x != '#') {

                            if (FOLLOW[B].insert(x).second)
                                changed = true;
                        }
                    }

                    if (beta.empty() || firstBeta.count('#')) {

                        for (char x : FOLLOW[A]) {

                            if (FOLLOW[B].insert(x).second)
                                changed = true;
                        }
                    }
                }
            }
        }
    }
}

// Remove immediate left recursion
void removeLeftRecursion() {

    vector<char> original;

    for (char x : nonTerminals)
        original.push_back(x);

    for (char A : original) {

        vector<string> alpha;
        vector<string> beta;

        for (string production : grammar[A]) {

            if (!production.empty() && production[0] == A) {

                alpha.push_back(production.substr(1));
            }
            else {

                beta.push_back(production);
            }
        }

        // No left recursion
        if (alpha.empty())
            continue;

        char newSymbol = 'Z';

        while (nonTerminals.count(newSymbol))
            newSymbol--;

        nonTerminals.insert(newSymbol);

        vector<string> newA;
        vector<string> newZ;

        for (string b : beta) {

            if (b == "#")
                newA.push_back(string(1, newSymbol));
            else
                newA.push_back(b + string(1, newSymbol));
        }

        for (string a : alpha) {

            newZ.push_back(a + string(1, newSymbol));
        }

        newZ.push_back("#");

        grammar[A] = newA;
        grammar[newSymbol] = newZ;
    }
}

// Find common prefix of two strings
string commonPrefix(string a, string b) {

    string prefix = "";

    int n = min(a.length(), b.length());

    for (int i = 0; i < n; i++) {

        if (a[i] == b[i])
            prefix += a[i];
        else
            break;
    }

    return prefix;
}

// Left factoring
void leftFactoring() {

    bool changed = true;

    while (changed) {

        changed = false;

        vector<char> symbols;

        for (char x : nonTerminals)
            symbols.push_back(x);

        for (char A : symbols) {

            vector<string> productions = grammar[A];

            if (productions.size() < 2)
                continue;

            string prefix = "";

            for (int i = 0; i < productions.size(); i++) {

                for (int j = i + 1; j < productions.size(); j++) {

                    string p = commonPrefix(
                        productions[i],
                        productions[j]
                    );

                    if (p.length() > prefix.length())
                        prefix = p;
                }
            }

            if (prefix.empty())
                continue;

            char newSymbol = 'Z';

            while (nonTerminals.count(newSymbol))
                newSymbol--;

            nonTerminals.insert(newSymbol);

            vector<string> newA;
            vector<string> newZ;

            bool addedPrefix = false;

            for (string p : productions) {

                if (p.substr(0, prefix.length()) == prefix) {

                    string remaining =
                        p.substr(prefix.length());

                    if (remaining.empty())
                        remaining = "#";

                    newZ.push_back(remaining);

                    if (!addedPrefix) {

                        newA.push_back(
                            prefix + string(1, newSymbol)
                        );

                        addedPrefix = true;
                    }
                }
                else {

                    newA.push_back(p);
                }
            }

            grammar[A] = newA;
            grammar[newSymbol] = newZ;

            changed = true;
            break;
        }
    }
}

// Construct LL(1) parsing table
bool constructTable() {

    bool valid = true;

    for (auto &rule : grammar) {

        char A = rule.first;

        for (string production : rule.second) {

            set<char> first = firstOfString(production);

            for (char terminal : first) {

                if (terminal == '#')
                    continue;

                if (!parsingTable[A][terminal].empty() &&
                    parsingTable[A][terminal] != production) {

                    cout << "Conflict at ["
                         << A << ", "
                         << terminal << "]\n";

                    valid = false;
                }

                parsingTable[A][terminal] = production;
            }

            // If epsilon is present, use FOLLOW
            if (first.count('#')) {

                for (char terminal : FOLLOW[A]) {

                    if (!parsingTable[A][terminal].empty() &&
                        parsingTable[A][terminal] != production) {

                        cout << "Conflict at ["
                             << A << ", "
                             << terminal << "]\n";

                        valid = false;
                    }

                    parsingTable[A][terminal] = production;
                }
            }
        }
    }

    return valid;
}

// Display grammar
void displayGrammar() {

    cout << "\nGrammar after transformation:\n";

    for (auto &rule : grammar) {

        cout << rule.first << " -> ";

        for (int i = 0; i < rule.second.size(); i++) {

            cout << rule.second[i];

            if (i != rule.second.size() - 1)
                cout << " / ";
        }

        cout << endl;
    }
}

// Display FIRST
void displayFirst() {

    cout << "\nFIRST:\n";

    for (char A : nonTerminals) {

        cout << "FIRST(" << A << ") = { ";

        for (char x : FIRST[A])
            cout << x << " ";

        cout << "}\n";
    }
}

// Display FOLLOW
void displayFollow() {

    cout << "\nFOLLOW:\n";

    for (char A : nonTerminals) {

        cout << "FOLLOW(" << A << ") = { ";

        for (char x : FOLLOW[A])
            cout << x << " ";

        cout << "}\n";
    }
}

// Display parsing table
void displayTable() {

    set<char> terminals;

    for (auto &rule : grammar) {

        for (string production : rule.second) {

            for (char c : production) {

                if (!isNonTerminal(c) && c != '#')
                    terminals.insert(c);
            }
        }
    }

    terminals.insert('$');

    cout << "\nLL(1) Parsing Table:\n\n";

    cout << "NT\t";

    for (char t : terminals)
        cout << t << "\t";

    cout << endl;

    for (char A : nonTerminals) {

        cout << A << "\t";

        for (char t : terminals) {

            if (parsingTable[A][t].empty())
                cout << "-\t";
            else
                cout << A << "->"
                     << parsingTable[A][t]
                     << "\t";
        }

        cout << endl;
    }
}

// Parse input string
void parseString(string input) {

    input += "$";

    stack<char> st;

    st.push('$');
    st.push(startSymbol);

    int index = 0;

    cout << "\nParsing Steps:\n\n";

    cout << "Stack\tInput\tAction\n";

    while (!st.empty()) {

        char top = st.top();
        char current = input[index];

        // Display stack
        string stackContent = "";

        stack<char> temp = st;
        vector<char> v;

        while (!temp.empty()) {
            v.push_back(temp.top());
            temp.pop();
        }

        for (int i = v.size() - 1; i >= 0; i--)
            stackContent += v[i];

        string remainingInput =
            input.substr(index);

        cout << stackContent
             << "\t"
             << remainingInput
             << "\t";

        // Accept
        if (top == '$' && current == '$') {

            cout << "ACCEPT\n";
            return;
        }

        // Terminal
        if (!isNonTerminal(top)) {

            if (top == current) {

                cout << "Match " << current << "\n";

                st.pop();
                index++;
            }
            else {

                cout << "ERROR\n";
                cout << "\nResult: REJECT\n";
                return;
            }
        }

        // Non-terminal
        else {

            string production =
                parsingTable[top][current];

            if (production.empty()) {

                cout << "ERROR\n";
                cout << "\nResult: REJECT\n";
                return;
            }

            cout << top << " -> "
                 << production << "\n";

            st.pop();

            if (production != "#") {

                for (int i = production.length() - 1;
                     i >= 0;
                     i--) {

                    st.push(production[i]);
                }
            }
        }
    }

    cout << "\nResult: REJECT\n";
}

// Main
int main() {

    int n;

    cout << "Enter number of productions: ";
    cin >> n;

    cout << "\nEnter productions in format:\n";
    cout << "A aB\n";
    cout << "Use # for epsilon.\n\n";

    for (int i = 0; i < n; i++) {

        char A;
        string production;

        cin >> A >> production;

        grammar[A].push_back(production);
        nonTerminals.insert(A);

        if (i == 0)
            startSymbol = A;
    }

    // Remove left recursion
    removeLeftRecursion();

    // Left factoring
    leftFactoring();

    displayGrammar();

    // FIRST and FOLLOW
    calculateFirst();
    calculateFollow();

    displayFirst();
    displayFollow();

    // Construct table
    if (!constructTable()) {

        cout << "\nGrammar is NOT LL(1).\n";
        return 0;
    }

    cout << "\nGrammar is LL(1).\n";

    displayTable();

    // Parse input
    string input;

    cout << "\nEnter string to parse: ";
    cin >> input;

    parseString(input);

    return 0;
}
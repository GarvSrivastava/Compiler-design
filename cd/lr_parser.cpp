#include <bits/stdc++.h>
using namespace std;

struct Production {
    char lhs;
    string rhs;
};

struct Item {
    int prod, dot;
    char lookahead;

    bool operator<(const Item& other) const {
        if (prod != other.prod) return prod < other.prod;
        if (dot != other.dot) return dot < other.dot;
        return lookahead < other.lookahead;
    }
};

vector<Production> productions;
set<char> nonTerminals, terminals;
map<char, set<char> > FIRST;
vector<set<Item> > states;
map<pair<int, char>, int> transitions;
map<pair<int, char>, string> ACTION;
map<pair<int, char>, int> GOTO_TABLE;

const char EPS = '#';
const char END = '$';

bool isNonTerminal(char c) {
    return nonTerminals.count(c) > 0;
}

set<char> firstOfString(const string& s) {
    set<char> result;
    if (s.empty()) {
        result.insert(EPS);
        return result;
    }

    bool allNullable = true;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == EPS) {
            result.insert(EPS);
            continue;
        }

        if (!isNonTerminal(c)) {
            result.insert(c);
            allNullable = false;
            break;
        }

        map<char, set<char> >::const_iterator fit = FIRST.find(c);
        if (fit != FIRST.end()) {
            for (set<char>::const_iterator it = fit->second.begin(); it != fit->second.end(); ++it) {
                if (*it != EPS) result.insert(*it);
            }
            if (fit->second.count(EPS) == 0) {
                allNullable = false;
                break;
            }
        } else {
            allNullable = false;
            break;
        }
    }

    if (allNullable) result.insert(EPS);
    return result;
}

void computeFirst() {
    bool changed = true;
    while (changed) {
        changed = false;
        for (size_t i = 0; i < productions.size(); ++i) {
            const Production& p = productions[i];
            set<char> f = firstOfString(p.rhs);
            size_t before = FIRST[p.lhs].size();
            FIRST[p.lhs].insert(f.begin(), f.end());
            if (FIRST[p.lhs].size() != before) changed = true;
        }
    }
}

set<Item> closure(set<Item> items) {
    bool changed = true;
    while (changed) {
        changed = false;
        set<Item> additions;

        for (set<Item>::const_iterator it = items.begin(); it != items.end(); ++it) {
            const Item& item = *it;
            const Production& p = productions[item.prod];
            if (item.dot >= (int)p.rhs.size()) continue;

            char B = p.rhs[item.dot];
            if (!isNonTerminal(B)) continue;

            string beta = p.rhs.substr(item.dot + 1);
            beta += item.lookahead;
            set<char> lookaheads = firstOfString(beta);

            for (size_t j = 0; j < productions.size(); ++j) {
                if (productions[j].lhs != B) continue;
                for (set<char>::const_iterator a = lookaheads.begin(); a != lookaheads.end(); ++a) {
                    if (*a != EPS) additions.insert(Item{(int)j, 0, *a});
                }
            }
        }

        for (set<Item>::const_iterator it = additions.begin(); it != additions.end(); ++it) {
            if (items.insert(*it).second) changed = true;
        }
    }
    return items;
}

set<Item> goTo(const set<Item>& items, char symbol) {
    set<Item> moved;
    for (set<Item>::const_iterator it = items.begin(); it != items.end(); ++it) {
        const Item& item = *it;
        const Production& p = productions[item.prod];
        if (item.dot < (int)p.rhs.size() && p.rhs[item.dot] == symbol) {
            moved.insert(Item{item.prod, item.dot + 1, item.lookahead});
        }
    }
    if (moved.empty()) return moved;
    return closure(moved);
}

string itemToString(const Item& item) {
    const Production& p = productions[item.prod];
    string rhs;
    for (int i = 0; i <= (int)p.rhs.size(); ++i) {
        if (i == item.dot) rhs += '.';
        if (i < (int)p.rhs.size()) rhs += p.rhs[i];
    }
    return "[" + string(1, p.lhs) + " -> " + rhs + ", " + string(1, item.lookahead) + "]";
}

void buildCanonicalCollection() {
    set<Item> initial;
    initial.insert(Item{0, 0, END});
    states.push_back(closure(initial));

    map<set<Item>, int> stateNumber;
    stateNumber[states[0]] = 0;

    for (int i = 0; i < (int)states.size(); ++i) {
        set<char> symbols;
        for (set<Item>::const_iterator it = states[i].begin(); it != states[i].end(); ++it) {
            const Production& p = productions[it->prod];
            if (it->dot < (int)p.rhs.size()) symbols.insert(p.rhs[it->dot]);
        }

        for (set<char>::const_iterator sym = symbols.begin(); sym != symbols.end(); ++sym) {
            set<Item> next = goTo(states[i], *sym);
            if (next.empty()) continue;

            int j;
            map<set<Item>, int>::const_iterator found = stateNumber.find(next);
            if (found == stateNumber.end()) {
                j = (int)states.size();
                states.push_back(next);
                stateNumber[next] = j;
            } else {
                j = found->second;
            }
            transitions[make_pair(i, *sym)] = j;
        }
    }
}

bool addAction(int state, char terminal, const string& action) {
    pair<int, char> key = make_pair(state, terminal);
    map<pair<int, char>, string>::const_iterator found = ACTION.find(key);
    if (found != ACTION.end() && found->second != action) {
        cout << "\nGrammar is NOT LR(1)!\n";
        cout << "Conflict in ACTION[" << state << ", " << terminal << "]: "
             << found->second << " versus " << action << "\n";
        return false;
    }
    ACTION[key] = action;
    return true;
}

bool buildParsingTables() {
    for (int i = 0; i < (int)states.size(); ++i) {
        for (set<Item>::const_iterator it = states[i].begin(); it != states[i].end(); ++it) {
            const Item& item = *it;
            const Production& p = productions[item.prod];

            if (item.dot < (int)p.rhs.size()) {
                char symbol = p.rhs[item.dot];
                map<pair<int, char>, int>::const_iterator tr = transitions.find(make_pair(i, symbol));
                if (tr == transitions.end()) continue;

                if (isNonTerminal(symbol)) {
                    GOTO_TABLE[make_pair(i, symbol)] = tr->second;
                } else {
                    if (!addAction(i, symbol, "s" + to_string(tr->second))) return false;
                }
            } else {
                if (item.prod == 0 && item.lookahead == END) {
                    if (!addAction(i, END, "acc")) return false;
                } else {
                    if (!addAction(i, item.lookahead, "r" + to_string(item.prod))) return false;
                }
            }
        }
    }
    return true;
}

void printItemSets() {
    cout << "\n===== CANONICAL LR(1) ITEM SETS =====\n";
    for (int i = 0; i < (int)states.size(); ++i) {
        cout << "\nI" << i << ":\n";
        for (set<Item>::const_iterator it = states[i].begin(); it != states[i].end(); ++it)
            cout << "  " << itemToString(*it) << "\n";
    }

    cout << "\n===== TRANSITIONS =====\n";
    for (map<pair<int, char>, int>::const_iterator it = transitions.begin(); it != transitions.end(); ++it) {
        cout << "GOTO(I" << it->first.first << ", " << it->first.second << ") = I" << it->second << "\n";
    }
}

void printTables() {
    vector<char> terminalList(terminals.begin(), terminals.end());
    terminalList.push_back(END);
    vector<char> ntList;
    for (set<char>::const_iterator it = nonTerminals.begin(); it != nonTerminals.end(); ++it) {
        if (*it != productions[0].lhs) ntList.push_back(*it);
    }

    cout << "\n===== ACTION TABLE =====\n";
    cout << left << setw(8) << "State";
    for (size_t i = 0; i < terminalList.size(); ++i) cout << setw(10) << terminalList[i];
    cout << "\n";

    for (int i = 0; i < (int)states.size(); ++i) {
        cout << left << setw(8) << i;
        for (size_t j = 0; j < terminalList.size(); ++j) {
            map<pair<int, char>, string>::const_iterator it = ACTION.find(make_pair(i, terminalList[j]));
            if (it == ACTION.end()) cout << setw(10) << "-";
            else cout << setw(10) << it->second;
        }
        cout << "\n";
    }

    cout << "\n===== GOTO TABLE =====\n";
    cout << left << setw(8) << "State";
    for (size_t i = 0; i < ntList.size(); ++i) cout << setw(10) << ntList[i];
    cout << "\n";

    for (int i = 0; i < (int)states.size(); ++i) {
        cout << left << setw(8) << i;
        for (size_t j = 0; j < ntList.size(); ++j) {
            map<pair<int, char>, int>::const_iterator it = GOTO_TABLE.find(make_pair(i, ntList[j]));
            if (it == GOTO_TABLE.end()) cout << setw(10) << "-";
            else cout << setw(10) << it->second;
        }
        cout << "\n";
    }

    cout << "\n===== PRODUCTIONS =====\n";
    for (int i = 1; i < (int)productions.size(); ++i) {
        cout << "r" << i << ": " << productions[i].lhs << " -> ";
        if (productions[i].rhs.empty()) cout << "#";
        else cout << productions[i].rhs;
        cout << "\n";
    }
}

bool parseInput(string input) {
    input += END;
    vector<int> stateStack(1, 0);
    vector<char> symbolStack;
    int pos = 0;
    int step = 1;

    cout << "\n===== PARSING STEPS =====\n";
    cout << left << setw(8) << "Step" << setw(25) << "Stack" << setw(20) << "Input" << "Action\n";

    while (true) {
        if (pos >= (int)input.size()) {
            cout << "ERROR: Unexpected end of input.\nResult: REJECTED\n";
            return false;
        }

        int state = stateStack.back();
        char lookahead = input[pos];
        string stackText = "0";
        for (size_t i = 0; i < symbolStack.size(); ++i) {
            stackText += " ";
            stackText += symbolStack[i];
            stackText += " ";
            stackText += to_string(stateStack[i + 1]);
        }

        cout << left << setw(8) << step++ << setw(25) << stackText
             << setw(20) << input.substr(pos);

        map<pair<int, char>, string>::const_iterator it = ACTION.find(make_pair(state, lookahead));
        if (it == ACTION.end()) {
            cout << "ERROR: No ACTION entry\n\nResult: REJECTED\n";
            return false;
        }

        string action = it->second;
        cout << action;

        if (action == "acc") {
            cout << " (accept)\n\nResult: ACCEPTED\n";
            return true;
        }

        if (action[0] == 's') {
            int nextState = stoi(action.substr(1));
            symbolStack.push_back(lookahead);
            stateStack.push_back(nextState);
            ++pos;
            cout << " (shift)\n";
        } else if (action[0] == 'r') {
            int productionIndex = stoi(action.substr(1));
            const Production& p = productions[productionIndex];
            int length = (int)p.rhs.size();
            for (int k = 0; k < length; ++k) {
                if (!symbolStack.empty()) symbolStack.pop_back();
                if (stateStack.size() > 1) stateStack.pop_back();
            }

            int currentState = stateStack.back();
            map<pair<int, char>, int>::const_iterator go = GOTO_TABLE.find(make_pair(currentState, p.lhs));
            if (go == GOTO_TABLE.end()) {
                cout << " (ERROR: No GOTO entry)\n\nResult: REJECTED\n";
                return false;
            }

            symbolStack.push_back(p.lhs);
            stateStack.push_back(go->second);
            cout << " (reduce " << p.lhs << " -> ";
            if (p.rhs.empty()) cout << "#";
            else cout << p.rhs;
            cout << ")\n";
        } else {
            cout << "\nResult: REJECTED\n";
            return false;
        }
    }
}

int main() {
    int n;
    cout << "Enter number of grammar productions: ";
    if (!(cin >> n) || n <= 0) {
        cout << "Grammar must contain at least one production.\n";
        return 1;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    vector<Production> userProductions;
    cout << "Enter productions one per line using ->\n";
    cout << "Use # for epsilon. Example: S -> CC\n";

    for (int i = 0; i < n; ++i) {
        string line;
        getline(cin, line);
        line.erase(remove_if(line.begin(), line.end(), [](unsigned char c) { return isspace(c); }), line.end());

        size_t arrow = line.find("->");
        if (arrow == string::npos || arrow != 1 || line.size() <= arrow + 2) {
            cout << "Invalid production format. Use a single-character non-terminal, e.g. S -> aA or S -> #.\n";
            return 1;
        }

        char lhs = line[0];
        if (!isupper(static_cast<unsigned char>(lhs))) {
            cout << "Invalid production: left-hand side must be an uppercase non-terminal.\n";
            return 1;
        }

        string rhs = line.substr(arrow + 2);
        if (rhs == "#") rhs = "";
        if (rhs.find('#') != string::npos) {
            cout << "Invalid production: use # only as the complete epsilon right-hand side.\n";
            return 1;
        }
        if (rhs.find('$') != string::npos) {
            cout << "Invalid production: $ is reserved as the end marker.\n";
            return 1;
        }

        userProductions.push_back(Production{lhs, rhs});
        nonTerminals.insert(lhs);
    }

    char startSymbol = userProductions[0].lhs;
    char augmented = 'Z';
    while (nonTerminals.count(augmented) || augmented == startSymbol) {
        if (augmented == 'A') {
            cout << "Cannot find an unused uppercase symbol for the augmented start rule.\n";
            return 1;
        }
        --augmented;
    }

    productions.push_back(Production{augmented, string(1, startSymbol)});
    nonTerminals.insert(augmented);
    for (size_t i = 0; i < userProductions.size(); ++i) productions.push_back(userProductions[i]);

    for (size_t i = 0; i < userProductions.size(); ++i) {
        const Production& p = userProductions[i];
        for (size_t j = 0; j < p.rhs.size(); ++j) {
            char c = p.rhs[j];
            if (isupper(static_cast<unsigned char>(c))) {
                if (!nonTerminals.count(c)) {
                    cout << "Non-terminal " << c << " has no production.\n";
                    return 1;
                }
            } else {
                terminals.insert(c);
            }
        }
    }

    computeFirst();
    buildCanonicalCollection();

    if (!buildParsingTables()) {
        cout << "Parsing stopped because the grammar is not LR(1).\n";
        return 1;
    }

    cout << "Grammar is LR(1) (no ACTION-table conflicts found).\n";
    printItemSets();
    printTables();

    string input;
    cout << "\nEnter input string (without $; use # for empty input): ";
    cin >> input;
    if (input == "#") input = "";

    for (size_t i = 0; i < input.size(); ++i) {
        if (!terminals.count(input[i])) {
            cout << "Invalid input symbol: " << input[i] << "\n";
            return 1;
        }
    }

    parseInput(input);
    return 0;
}

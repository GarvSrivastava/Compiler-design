#include <bits/stdc++.h>
using namespace std;

map<char, vector<string>> grammar;
map<char, set<char>> FIRST, FOLLOW;
set<char> nonTerminals;
char startSymbol;

// Function to find FIRST of a string
set<char> firstOfString(string s)
{
    set<char> result;

    // Empty string
    if (s.empty())
    {
        result.insert('#');
        return result;
    }

    bool allEpsilon = true;

    for (char symbol : s)
    {
        // If terminal
        if (!isupper(symbol))
        {
            result.insert(symbol);
            allEpsilon = false;
            break;
        }

        // If non-terminal
        for (char x : FIRST[symbol])
        {
            if (x != '#')
                result.insert(x);
        }

        // If this non-terminal cannot produce epsilon
        if (FIRST[symbol].find('#') == FIRST[symbol].end())
        {
            allEpsilon = false;
            break;
        }
    }

    if (allEpsilon)
        result.insert('#');

    return result;
}

// Compute FIRST sets
void computeFirst()
{
    bool changed = true;

    while (changed)
    {
        changed = false;

        for (auto &p : grammar)
        {
            char nt = p.first;

            for (string production : p.second)
            {
                set<char> temp = firstOfString(production);

                int oldSize = FIRST[nt].size();

                for (char x : temp)
                    FIRST[nt].insert(x);

                if (FIRST[nt].size() != oldSize)
                    changed = true;
            }
        }
    }
}

// Compute FOLLOW sets
void computeFollow()
{
    // $ is placed in FOLLOW of start symbol
    FOLLOW[startSymbol].insert('$');

    bool changed = true;

    while (changed)
    {
        changed = false;
c
        for (auto &p : grammar)
        {
            char A = p.first;

            for (string production : p.second)
            {
                for (int i = 0; i < production.length(); i++)
                {
                    char B = production[i];

                    // We only need FOLLOW for non-terminals
                    if (!isupper(B))
                        continue;

                    string beta = production.substr(i + 1);

                    set<char> firstBeta = firstOfString(beta);

                    int oldSize = FOLLOW[B].size();

                    // FIRST(beta) - epsilon
                    for (char x : firstBeta)
                    {
                        if (x != '#')
                            FOLLOW[B].insert(x);
                    }

                    // If beta can produce epsilon
                    // OR B is at the end
                    if (beta.empty() ||
                        firstBeta.find('#') != firstBeta.end())
                    {
                        for (char x : FOLLOW[A])
                            FOLLOW[B].insert(x);
                    }

                    if (FOLLOW[B].size() != oldSize)
                        changed = true;
                }
            }
        }
    }
}

int main()
{
    int n;

    cout << "Enter number of productions: ";
    cin >> n;

    cout << "\nEnter productions in the form A->xyz\n";
    cout << "Use # for epsilon.\n\n";

    for (int i = 0; i < n; i++)
    {
        string production;
        cin >> production;

        char lhs = production[0];

        // Find -> 
        int pos = production.find("->");

        string rhs = production.substr(pos + 2);

        nonTerminals.insert(lhs);

        // Handle alternatives separated by |
        string current = "";

        for (char c : rhs)
        {
            if (c == '|')
            {
                grammar[lhs].push_back(current);
                current = "";
            }
            else
            {
                current += c;
            }
        }

        if (!current.empty())
            grammar[lhs].push_back(current);
    }

    // First LHS is the start symbol
    startSymbol = grammar.begin()->first;

    computeFirst();
    computeFollow();

    cout << "\n-------------------------\n";
    cout << "FIRST SETS\n";
    cout << "-------------------------\n";

    for (char nt : nonTerminals)
    {
        cout << "FIRST(" << nt << ") = { ";

        for (char x : FIRST[nt])
        {
            cout << x << " ";
        }

        cout << "}\n";
    }

    cout << "\n-------------------------\n";
    cout << "FOLLOW SETS\n";
    cout << "-------------------------\n";

    for (char nt : nonTerminals)
    {
        cout << "FOLLOW(" << nt << ") = { ";

        for (char x : FOLLOW[nt])
        {
            cout << x << " ";
        }

        cout << "}\n";
    }

    cout << "\nFIRST and FOLLOW sets are generated.\n";

    return 0;
}
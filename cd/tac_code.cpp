
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <unordered_map>
#include <cctype>
#include <stdexcept>
using namespace std;

struct Instruction {
    string op, arg1, arg2, result;
};

struct Triple {
    string op, arg1, arg2;
};

vector<Instruction> code;
vector<Triple> triples;
unordered_map<string, int> tempIndex;
int tempCount = 0;

string newTemp() {
    return "t" + to_string(++tempCount);
}

class Parser {
    string s;
    size_t pos = 0;

    void skipSpaces() {
        while (pos < s.size() &&
               isspace(static_cast<unsigned char>(s[pos])))
            pos++;
    }

    bool match(char c) {
        skipSpaces();

        if (pos < s.size() && s[pos] == c) {
            pos++;
            return true;
        }

        return false;
    }

    string parseOperand() {
        skipSpaces();
        size_t start = pos;

        if (pos < s.size() &&
            (isalpha(static_cast<unsigned char>(s[pos])) ||
             s[pos] == '_')) {

            pos++;

            while (pos < s.size() &&
                   (isalnum(static_cast<unsigned char>(s[pos])) ||
                    s[pos] == '_'))
                pos++;

        } else if (pos < s.size() &&
                   isdigit(static_cast<unsigned char>(s[pos]))) {

            while (pos < s.size() &&
                   isdigit(static_cast<unsigned char>(s[pos])))
                pos++;

            if (pos < s.size() && s[pos] == '.') {
                pos++;

                if (pos >= s.size() ||
                    !isdigit(static_cast<unsigned char>(s[pos])))
                    throw runtime_error("Invalid number.");

                while (pos < s.size() &&
                       isdigit(static_cast<unsigned char>(s[pos])))
                    pos++;
            }

        } else {
            throw runtime_error("Expected an operand.");
        }

        return s.substr(start, pos - start);
    }

    string factor() {
        skipSpaces();

        if (match('+'))
            return factor();

        if (match('-')) {
            string value = factor();
            string temp = newTemp();

            code.push_back({"-", "0", value, temp});
            tempIndex[temp] = static_cast<int>(code.size()) - 1;

            return temp;
        }

        if (match('(')) {
            string value = expression();

            if (!match(')'))
                throw runtime_error("Missing closing parenthesis.");

            return value;
        }

        return parseOperand();
    }

    string term() {
        string left = factor();

        while (true) {
            skipSpaces();

            if (pos >= s.size() ||
                (s[pos] != '*' && s[pos] != '/'))
                break;

            char op = s[pos++];
            string right = factor();
            string temp = newTemp();

            code.push_back({string(1, op), left, right, temp});
            tempIndex[temp] = static_cast<int>(code.size()) - 1;

            left = temp;
        }

        return left;
    }

    string expression() {
        string left = term();

        while (true) {
            skipSpaces();

            if (pos >= s.size() ||
                (s[pos] != '+' && s[pos] != '-'))
                break;

            char op = s[pos++];
            string right = term();
            string temp = newTemp();

            code.push_back({string(1, op), left, right, temp});
            tempIndex[temp] = static_cast<int>(code.size()) - 1;

            left = temp;
        }

        return left;
    }

public:
    explicit Parser(string input) : s(input) {}

    string parse() {
        string result = expression();
        skipSpaces();

        if (pos != s.size())
            throw runtime_error("Unexpected character in expression.");

        return result;
    }
};

string tripleOperand(const string& operand) {
    auto it = tempIndex.find(operand);

    if (it != tempIndex.end())
        return "(" + to_string(it->second) + ")";

    return operand;
}

void generateTriples() {
    triples.clear();

    for (const auto& ins : code) {
        if (ins.op == "=") {
            // Assignment: source value followed by destination variable.
            triples.push_back({
                "=",
                tripleOperand(ins.arg1),
                ins.result
            });
        } else {
            triples.push_back({
                ins.op,
                tripleOperand(ins.arg1),
                tripleOperand(ins.arg2)
            });
        }
    }
}

void printTAC() {
    cout << "\n========== THREE-ADDRESS CODE ==========\n";

    for (const auto& ins : code) {
        if (ins.op == "=") {
            cout << ins.result << " = " << ins.arg1 << '\n';
        } else {
            cout << ins.result << " = "
                 << ins.arg1 << " " << ins.op << " "
                 << ins.arg2 << '\n';
        }
    }
}

void printQuadruples() {
    cout << "\n================ QUADRUPLES ================\n";

    cout << left << setw(10) << "Index"
         << setw(12) << "Operator"
         << setw(15) << "Argument 1"
         << setw(15) << "Argument 2"
         << "Result\n";

    for (size_t i = 0; i < code.size(); i++) {
        const auto& ins = code[i];

        cout << left << setw(10) << i
             << setw(12) << ins.op
             << setw(15) << ins.arg1
             << setw(15) << ins.arg2
             << ins.result << '\n';
    }
}

void printTriples() {
    cout << "\n================ TRIPLES ================\n";

    cout << left << setw(10) << "Index"
         << setw(12) << "Operator"
         << setw(15) << "Argument 1"
         << "Argument 2\n";

    for (size_t i = 0; i < triples.size(); i++) {
        cout << left << setw(10) << i
             << setw(12) << triples[i].op
             << setw(15) << triples[i].arg1
             << triples[i].arg2 << '\n';
    }
}

void printIndirectTriples() {
    cout << "\n============ INDIRECT TRIPLES ============\n";

    cout << left << setw(15) << "Pointer Index"
         << setw(15) << "Triple Index"
         << "Referenced Instruction\n";

    for (size_t i = 0; i < triples.size(); i++) {
        cout << left << setw(15) << i
             << setw(15) << i
             << triples[i].op << ", "
             << triples[i].arg1 << ", "
             << triples[i].arg2 << '\n';
    }
}

bool validIdentifier(const string& name) {
    if (name.empty())
        return false;

    if (!(isalpha(static_cast<unsigned char>(name[0])) ||
          name[0] == '_'))
        return false;

    for (char c : name) {
        if (!(isalnum(static_cast<unsigned char>(c)) ||
              c == '_'))
            return false;
    }

    return true;
}

string trim(string s) {
    size_t first = s.find_first_not_of(" \t\r\n");

    if (first == string::npos)
        return "";

    size_t last = s.find_last_not_of(" \t\r\n");

    return s.substr(first, last - first + 1);
}

int main() {
    try {
        string input;

        cout << "Enter an arithmetic expression:\n";
        getline(cin, input);

        input = trim(input);

        if (input.empty())
            throw runtime_error("Expression cannot be empty.");

        string lhs, expression = input;
        size_t eq = input.find('=');

        if (eq != string::npos) {
            if (input.find('=', eq + 1) != string::npos)
                throw runtime_error("Only one assignment is allowed.");

            lhs = trim(input.substr(0, eq));
            expression = trim(input.substr(eq + 1));

            if (!validIdentifier(lhs))
                throw runtime_error("Invalid assignment variable.");

            if (expression.empty())
                throw runtime_error("Missing assignment expression.");
        }

        Parser parser(expression);
        string result = parser.parse();

        if (!lhs.empty())
            code.push_back({"=", result, "-", lhs});

        generateTriples();

        cout << "\nExpression result: " << result << '\n';

        if (!lhs.empty())
            cout << "Assigned to variable: " << lhs << '\n';

        printTAC();
        printQuadruples();
        printTriples();
        printIndirectTriples();

        cout << "\nResult: Intermediate code generated successfully.\n";
    }
    catch (const exception& e) {
        cout << "\nError: " << e.what() << '\n';
        return 1;
    }

    return 0;
}

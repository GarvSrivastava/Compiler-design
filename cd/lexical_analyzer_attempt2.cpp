#include <iostream>
#include <fstream>
#include <vector>
#include <iomanip>
#include <cctype>

using namespace std;

struct Symbol
{
    string name;
    string type;
    int line;
};

struct Error
{
    char ch;
    int line;
};

vector<Symbol> symbolTable;
vector<Error> errors;

string keywords[] =
{
    "int","float","double","char","if","else","for","while",
    "return","void","break","continue","switch","case",
    "default","do","long","short","signed","unsigned",
    "const","static"
};

bool isKeyword(string word)
{
    for(string k : keywords)
    {
        if(word == k)
            return true;
    }
    return false;
}

bool exists(string name)
{
    for(Symbol s : symbolTable)
    {
        if(s.name == name)
            return true;
    }
    return false;
}

void addSymbol(string name,string type,int line)
{
    if(!exists(name))
    {
        Symbol s;
        s.name=name;
        s.type=type;
        s.line=line;
        symbolTable.push_back(s);
    }
}

int main()
{
    ifstream file("input.cpp");

    if(!file)
    {
        cout<<"Cannot open file.\n";
        return 0;
    }

    char ch;
    int line=1;
    int tokenCount=0;

    cout<<left;
    cout<<setw(15)<<"TOKEN TYPE"
        <<setw(20)<<"LEXEME"
        <<"LINE"<<endl;

    cout<<"--------------------------------------------------"<<endl;

    while(file.get(ch))
    {
        if(ch=='\n')
        {
            line++;
            continue;
        }

        if(isspace(ch))
            continue;

        // Identifier or Keyword
        if(isalpha(ch) || ch=='_')
        {
            string word;
            word+=ch;

            while(file.get(ch) && (isalnum(ch) || ch=='_'))
            {
                word+=ch;
            }

            if(file)
                file.unget();

            if(isKeyword(word))
            {
                cout<<setw(15)<<"KEYWORD"
                    <<setw(20)<<word
                    <<line<<endl;
            }
            else
            {
                cout<<setw(15)<<"IDENTIFIER"
                    <<setw(20)<<word
                    <<line<<endl;

                addSymbol(word,"Identifier",line);
            }

            tokenCount++;
        }

        // Constant
        else if(isdigit(ch))
        {
            string number;
            bool dot=false;

            number+=ch;

            while(file.get(ch))
            {
                if(isdigit(ch))
                {
                    number+=ch;
                }
                else if(ch=='.')
                {
                    if(dot)
                    {
                        Error e;
                        e.ch=ch;
                        e.line=line;
                        errors.push_back(e);
                        break;
                    }
                    else
                    {
                        dot=true;
                        number+=ch;
                    }
                    
                }
                else
                {
                    file.unget();
                    break;
                }
            }

            cout<<setw(15)<<"CONSTANT"
                <<setw(20)<<number
                <<line<<endl;

            addSymbol(number,"Constant",line);

            tokenCount++;
        }

        // Operator
        else if(ch=='+'||ch=='-'||ch=='*'||ch=='/'||
                ch=='='||ch=='<'||ch=='>'||
                ch=='%'||ch=='!')
        {
            cout<<setw(15)<<"OPERATOR"
                <<setw(20)<<ch
                <<line<<endl;

            tokenCount++;
        }

        // Delimiter
        else if(ch=='('||ch==')'||ch=='{'||ch=='}'||
                ch=='['||ch==']'||ch==';'||ch==',')
        {
            cout<<setw(15)<<"DELIMITER"
                <<setw(20)<<ch
                <<line<<endl;

            tokenCount++;
        }

        // Ignore valid characters
        else if(ch=='"' || ch=='\'' || ch=='.')
        {
            continue;
        }

        // Lexical Error
        else
        {
            Error e;
            e.ch=ch;
            e.line=line;
            errors.push_back(e);
        }
    }

    file.close();

    cout<<"\n\n";
    cout<<"=================== SYMBOL TABLE ==================="<<endl;

    cout<<left;
    cout<<setw(20)<<"Symbol Name"
        <<setw(15)<<"Type"
        <<"First Seen Line"<<endl;

    cout<<"----------------------------------------------------"<<endl;

    for(Symbol s : symbolTable)
    {
        cout<<setw(20)<<s.name
            <<setw(15)<<s.type
            <<s.line<<endl;
    }

    cout<<"\nTotal Tokens : "<<tokenCount<<endl;

    cout<<"\n================ LEXICAL ERRORS ================="<<endl;

    if(errors.empty())
    {
        cout<<"No lexical errors found."<<endl;
    }
    else
    {
        for(Error e : errors)
        {
            cout<<"Line "<<e.line
                <<" : Invalid Character '"<<e.ch<<"'"<<endl;
        }
    }

    return 0;
}
#include<bits/stdc++.h>
using namespace std;

int main(){
    

    map<char, int> mp;
    mp['+'] = 0;
    mp['-'] = 1;
    mp['*'] = 2;
    mp['/'] = 2;
    mp['$'] = 4;

    vector<vector<char>> precedence_table = {
        {'>', '>', '<', '<', '>'},
        {'>', '>', '<', '<', '>'},
        {'>', '>', '>', '>', '>'},
        {'>', '>', '>', '>', '>'},
        {'<', '<', '<', '<', '='}
    };

    string s;
    cout << "Type your string : " << '\n';
    cin >> s;

    s += '$';
    string st = "$";
    int i = 0;

    while(true){
        if(st == "$E" && s[i] == '$'){
            cout << st << " " << s.substr(i) << " " << " Accepted\n";
            break;
        }

        char stack_top = st.back();
        char input = s[i];

        if(isalnum(input)){
            st.push_back(input);
            i++;

            cout << st << " " << s.substr(i) << " " << "Shifted\n";
            continue;
        }

        int j = st.size() - 1;
        while(j >= 0 && isalnum(st[j])){
            j--;
        }

        char st_operator = st[j];

        int row = mp[st_operator];
        int col = mp[input];

        char relation = precedence_table[row][col];

        if(relation == '<'){
            st.push_back(input);
            i++;
            cout << st << " " << s.substr(i) << " " << "Shifted\n";
        }

        else if(relation == '>'){
            bool reduced = false;
            if(isalnum(st.back())){
                st.back() = 'E';
                reduced = true;
            }
            else if(st.size() >= 3){
                int n = st.size();

                if(st[n - 3] == 'E' && (st[n - 2] == '+' || st[n - 2] == '-' || st[n - 2] == '*' || st[n - 2] == '/') && st[n - 1] == 'E'){
                    st.erase(n - 3, 3);
                    st.push_back('E');
                    reduced = true;
                }
            }

            if(reduced == false){
                cout << st << " " << s.substr(i) << " " << "Rejected\n";
                break;
            }

            cout << st << " " << s.substr(i) << " " << "Reduced\n";
        }


        else{
            cout << st << " " << s.substr(i) << " " << "Rejected\n";
            break;
        }
    }
    return 0;

}
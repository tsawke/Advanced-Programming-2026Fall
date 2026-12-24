#include <bits/stdc++.h>

using namespace std;

int main(){
    string s;
    getline(cin, s);
    ofstream("f1.txt") << s;
    ifstream f1("f1.txt");
    getline(f1, s);
    for(char &c : s)if(c >= 'a' && c <= 'z')c -= 'a' - 'A';
    ofstream("f2.txt") << s;
    for(string p : {"f1.txt", "f2.txt"}){
        ifstream f(p);
        getline(f, s);
        cout << s << '\n';
    }
    return 0;
}

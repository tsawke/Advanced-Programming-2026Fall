#include <bits/stdc++.h>

using namespace std;

int main(){
    string s;
    getline(cin, s);
    int a(0), e(0), i(0), o(0), u(0);
    for(char c : s)switch(c){
        case 'a': case 'A': ++a; break;
        case 'e': case 'E': ++e; break;
        case 'i': case 'I': ++i; break;
        case 'o': case 'O': ++o; break;
        case 'u': case 'U': ++u; break;
    }
    cout << a + e + i + o + u << '\n';
    cout << "a: " << a << '\n' << "e: " << e << '\n' << "i: " << i << '\n';
    cout << "o: " << o << '\n' << "u: " << u << '\n';
    return 0;
}

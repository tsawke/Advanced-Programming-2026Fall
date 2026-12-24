#include <bits/stdc++.h>

using namespace std;

int main(){
    string s;
    getline(cin, s);
    int ans(0);
    for(unsigned char c : s){
        c = tolower(c);
        if(c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u')++ans;
    }
    cout << ans << '\n';
    return 0;
}

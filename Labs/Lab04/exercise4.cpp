#include <bits/stdc++.h>

using namespace std;

int main(){
    int *a = new int[5];
    for(int *p = a; p < a + 5; ++p)cin >> *p;
    for(int *p = a + 5; p != a;){
        --p;
        cout << *p << (p == a ? '\n' : ' ');
    }
    delete[] a;
    return 0;
}

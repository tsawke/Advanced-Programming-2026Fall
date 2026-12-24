#define _USE_MATH_DEFINES
#include <bits/stdc++.h>

#define PI M_PI
#define E M_E

using namespace std;

mt19937 rnd(random_device{}());
int rndd(int l, int r){return rnd() % (r - l + 1) + l;}

using ll = long long;
using unll = unsigned long long;
using uint = unsigned int;
using ld = long double;

template < typename T = int >
inline T read(void){
    T ret(0);
    short flag(1);
    char c = getchar();
    while(c != '-' && !isdigit(c))c = getchar();
    if(c == '-')flag = -1, c = getchar();
    while(isdigit(c)){
        ret *= 10;
        ret += int(c - '0');
        c = getchar();
    }
    ret *= flag;
    return ret;
}



int fill_array(double arr[], int size){
    int n(0);
    while(n < size){
        cout << "Enter value #" << n + 1 << ":";
        if(!(cin >> arr[n]))break;
        ++n;
    }
    return n;
}

void show_array(double *arr, int size){
    for(int i = 0; i < size; ++i)cout << (i ? " " : "") << arr[i];
    cout << '\n';
}

void reverse_array(double *arr, int size){
    if(size <= 1)return;
    swap(arr[0], arr[size - 1]);
    reverse_array(arr + 1, size - 2);
}

int main(){
    int size;
    cout << "Enter the size of an array: ";
    cin >> size;
    double *arr = new double[size];
    int n = fill_array(arr, size);
    cout << "The original array is: ";
    show_array(arr, n);
    reverse_array(arr, n);
    cout << "The reversed array is: ";
    show_array(arr, n);
    delete[] arr;

    // fprintf(stderr, "Time: %.6lf\n", (double)clock() / CLOCKS_PER_SEC);
    return 0;
}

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



void display(){
    cout << "Calculator Menu:\n1. Add\n2. Subtract\n3. Multiply\n4. Divide\n5. Modulus\n";
}

int Add(int a, int b){
    return a + b;
}

int Subtract(int a, int b){
    return a - b;
}

int Multiply(int a, int b){
    return a * b;
}

int Divide(int a, int b){
    return a / b;
}

int Modulus(int a, int b){
    return a % b;
}

int main(){
    int choice;
    int num1, num2;
    char continueChoice;
    display();

    do{
        cout << "Choose operation (1-5): ";
        cin >> choice;

        cout << "Enter first number: ";
        cin >> num1;
        cout << "Enter second number: ";
        cin >> num2;

        switch(choice){
            case 1: cout << "Result: " << Add(num1, num2) << endl; break;
            case 2: cout << "Result: " << Subtract(num1, num2) << endl; break;
            case 3: cout << "Result: " << Multiply(num1, num2) << endl; break;
            case 4: cout << "Result: " << Divide(num1, num2) << endl; break;
            case 5: cout << "Result: " << Modulus(num1, num2) << endl; break;
        }
        cout << "Press Y/y to continue, N/n to exit: ";
        cin >> continueChoice;

    }while(continueChoice == 'Y' || continueChoice == 'y');

    cout << "Done!" << endl;

    // fprintf(stderr, "Time: %.6lf\n", (double)clock() / CLOCKS_PER_SEC);
    return 0;
}

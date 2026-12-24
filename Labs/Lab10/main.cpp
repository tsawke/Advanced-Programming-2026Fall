#include <cstdio>
#include <iostream>
#include "function.h"

using namespace std;

int main(){
    const double a = 7;
    const double b = 2;

    printf("%g + %g = %g", a, b, add(a, b));
    cout << endl;
    printf("%g - %g = %g", a, b, sub(a, b));
    cout << endl;
    printf("%g * %g = %g", a, b, mul(a, b));
    cout << endl;
    printf("%g / %g = %g", a, b, divide(a, b));
    cout << endl;
    return 0;
}

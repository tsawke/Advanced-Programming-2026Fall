#include "matrix.h"
#include <cassert>
#include <cstdio>

using namespace std;

int main(){
    Matrix a(3, 4);
    Matrix b(3, 4);
    a(1, 2) = 3;
    b(2, 3) = 4;
    Matrix c = a + b;

    printf("a is:\n");
    a.display();
    printf("b is:\n");
    b.display();
    printf("c is:\n");
    c.display();

    Matrix d = a;
    assert(&d(1, 2) == &a(1, 2));
    printf("Before assignment,d is:\n");
    d.display();

    d = b;
    assert(&d(2, 3) == &b(2, 3));
    printf("After assignment,d is:\n");
    d.display();
    return 0;
}

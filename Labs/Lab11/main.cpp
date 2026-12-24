#include "rectangle.h"
#include <cstdio>

using namespace std;

int main(){
    Rectangle first;
    Rectangle second(4, 35.2);

    printf("     Rectangle 1\n");
    printf("----------------------\n");
    first.display();
    printf("\n     Rectangle 2\n");
    printf("----------------------\n");
    second.display();
    printf("The numbers of the rectangles are:%d\n", Rectangle::getCount());
    return 0;
}

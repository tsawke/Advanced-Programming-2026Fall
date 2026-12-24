#include <iostream>
#include "swap.h"

int main()
{
    int a, b;
    std::cout << "Please input two integers:";
    if (!(std::cin >> a >> b))
        return 1;

    std::cout << "Before swap:" << a << ',' << b << '\n';
    swap(a, b);
    std::cout << "After  swap:" << a << ',' << b << '\n';
    return 0;
}

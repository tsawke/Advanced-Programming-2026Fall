#include <iostream>
#include "sales.h"

int main()
{
    int n;
    std::cout << "Input n:";
    if (!(std::cin >> n) || n < 1 || n > SALES::QUATERS) {
        std::cout << "n is not correct.\n";
        return 1;
    }

    double values[SALES::QUATERS] = {};
    std::cout << "Please input " << n << " double values:";
    for (int i = 0; i < n; ++i) {
        if (!(std::cin >> values[i]))
            return 1;
    }

    SALES::Sales s;
    SALES::setSales(s, values, n);
    SALES::showSales(s, n);
    return 0;
}

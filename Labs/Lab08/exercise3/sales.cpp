#include <iostream>
#include "sales.h"

namespace SALES
{
    void setSales(Sales& s, const double ar[], int n)
    {
        s = Sales{};
        s.max = s.min = ar[0];
        for (int i = 0; i < n; ++i) {
            s.sales[i] = ar[i];
            s.average += ar[i];
            if (ar[i] > s.max)
                s.max = ar[i];
            if (ar[i] < s.min)
                s.min = ar[i];
        }
        s.average /= n;
    }

    void showSales(const Sales& s, int n)
    {
        std::cout << "Sales:";
        for (int i = 0; i < n; ++i)
            std::cout << s.sales[i] << (i + 1 == n ? '\n' : ' ');
        std::cout << "Average:" << s.average << '\n';
        std::cout << "Max:" << s.max << '\n';
        std::cout << "Min:" << s.min << '\n';
    }
}

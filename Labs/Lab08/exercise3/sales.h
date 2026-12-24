#ifndef SALES_H
#define SALES_H

namespace SALES
{
    const int QUATERS = 4;

    struct Sales
    {
        double sales[QUATERS];
        double average;
        double max;
        double min;
    };

    // Copies n values and computes their average, maximum, and minimum.
    void setSales(Sales& s, const double ar[], int n = 4);
    void showSales(const Sales& s, int n = 4);
}

#endif

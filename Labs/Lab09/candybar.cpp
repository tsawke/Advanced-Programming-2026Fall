#include <iostream>
#include "candybar.h"

void setCandyBar(CandyBar& cb)
{
    std::cout << "Enter brand name of a Candy bar: ";
    if (!(std::cin >> std::ws).getline(cb.brand, LEN))
        return;

    std::cout << "Enter weight of the Candy bar: ";
    if (!(std::cin >> cb.weight))
        return;

    std::cout << "Enter calories (an integer value) in the Candy bar: ";
    std::cin >> cb.calorie;
}

void setCandyBar(CandyBar* const cb)
{
    setCandyBar(*cb);
}

void showCandyBar(const CandyBar& cb)
{
    std::cout << "Brand: " << cb.brand << '\n'
              << "Weight: " << cb.weight << '\n'
              << "Calories: " << cb.calorie << '\n';
}

void showCandyBar(const CandyBar* cb)
{
    showCandyBar(*cb);
}

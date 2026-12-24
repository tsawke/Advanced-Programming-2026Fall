#include <iostream>
#include "candybar.h"

int main()
{
    CandyBar cb{};

    std::cout << "Call the set function of Passing by pointer:\n";
    setCandyBar(&cb);
    if (!std::cin)
        return 1;
    std::cout << "\nCall the show function of Passing by pointer:\n";
    showCandyBar(&cb);

    std::cout << "\nCall the set function of Passing by reference:\n";
    setCandyBar(cb);
    if (!std::cin)
        return 1;
    std::cout << "\nCall the show function of Passing by reference:\n";
    showCandyBar(cb);
    return 0;
}

#include <iostream>
#include <string>
#include "match.h"

int main()
{
    std::string text;
    char ch;
    std::cout << "Please input a string:\n";
    if (!std::getline(std::cin, text))
        return 1;
    std::cout << "Please input a character:\n";
    if (!std::cin.get(ch))
        return 1;

    const char* position = match(text.c_str(), ch);
    if (position)
        std::cout << position << '\n';
    else
        std::cout << "Not Found\n";
    return 0;
}

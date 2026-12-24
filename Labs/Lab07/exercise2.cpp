#include <cstring>
#include <iostream>

template <typename T>
T maxn(T items[], int count)
{
    T largest = items[0];
    for (int i = 1; i < count; ++i) {
        if (items[i] > largest) {
            largest = items[i];
        }
    }
    return largest;
}

template <>
const char* maxn<const char*>(const char* items[], int count)
{
    const char* longest = items[0];
    for (int i = 1; i < count; ++i) {
        if (std::strlen(items[i]) > std::strlen(longest)) {
            longest = items[i];
        }
    }
    return longest;
}

int main()
{
    int integers[] = {1, 2, 3, 4, 5};
    double decimals[] = {1.1, 2.7, -3.5, -2};
    const char* strings[] = {"this", "no body", "morning", "birds", "sky"};

    std::cout << "Max int is: " << maxn(integers, 5) << '\n';
    std::cout << "Max double is: " << maxn(decimals, 4) << '\n';
    std::cout << "Longest string is: " << maxn(strings, 5) << '\n';
    return 0;
}

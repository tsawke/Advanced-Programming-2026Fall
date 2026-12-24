#include "image.h"

#include <cstdio>

using namespace std;

int main(){
    struct Case{ long index; int length; int expected; };  // Input, axis size, expected index
    const Case cases[] = {
        {-1, 5, 0}, {0, 5, 0}, {4, 5, 4}, {5, 5, 4},  // Both edges and their neighbors
        {-1, 1, 0}, {0, 1, 0}, {1, 1, 0}  // Singleton axis always maps to zero
    };
    int failures = 0;
    for (const Case& test : cases){
        const int actual = clampIndex(test.index, test.length);  // Direct boundary check
        if (actual != test.expected){  // Record the failing input
            fprintf(stderr, "clampIndex(%ld, %d): expected %d, got %d\n",
                    test.index, test.length, test.expected, actual);
            ++failures;  // Continue through all cases
        }
    }
    printf("Boundary mapping: %d of 7 passed\n", 7 - failures);
    return failures ? 1 : 0;  // Signal failure to Make
}

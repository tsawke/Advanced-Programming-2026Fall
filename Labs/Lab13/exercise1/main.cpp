#include "stack.h"
#include <cstdio>

using namespace std;

void printAndPop(const char *name, Stack &stack){
    Item item;
    printf("%s:", name);
    while (stack.pop(item)){
        printf(" %lu", item);
    }
    printf("\n");
}

int main(){
    Stack original(3);
    printf("Empty at start: %s\n", original.isempty() ? "true" : "false");
    for (Item item = 10; item <= 30; item += 10){
        printf("Push %lu: %s\n", item, original.push(item) ? "true" : "false");
    }
    printf("Full: %s\n", original.isfull() ? "true" : "false");
    printf("Push 40: %s\n", original.push(40) ? "true" : "false");

    Stack copied(original);
    Stack assigned;
    assigned = original;

    Item item;
    original.pop(item);
    original.push(99);
    printf("Replace %lu with 99 in the original stack.\n", item);
    printAndPop("Original", original);
    printAndPop("Copy constructed", copied);
    printAndPop("Copy assigned", assigned);
    printf("Pop from empty stack: %s\n", original.pop(item) ? "true" : "false");
    return 0;
}

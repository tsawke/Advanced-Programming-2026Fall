#include <iostream>
#include <cstring>   // for strlen(), strcpy()

struct stringy
{
    char * str;     // points to a string
    int ct;         // length of string (not counting '\0')
};

// prototypes for set() and two overloading functions show() with default arguments
void set(stringy & target, const char * source);
void show(const stringy & value, int count = 1);
void show(const char * str, int count = 1);

int main()
{
    stringy beany;
    char testing[] = "Reality isn't what it used to be.";

    set(beany, testing);  // first argument is a reference,
                         // allocates space to hold copy of testing,
                         // sets str member of beany to point to the
                         // new block, copies testing to the new block,
                         // and sets ct member of beany

    show(beany);         // prints member string once
    show(beany, 2);      // prints member string twice

    testing[0] = 'D';
    testing[1] = 'u';
    show(testing);       // prints testing string once
    show(testing, 3);    // prints testing string thrice
    show("Done!");       // prints "Done" on the screen

    // free the memory
    delete[] beany.str;
    return 0;
}

// defines the three functions
void set(stringy & target, const char * source)
{
    const std::size_t length = std::strlen(source);
    target.str = new char[length + 1];
    std::strcpy(target.str, source);
    target.ct = static_cast<int>(length);
}

void show(const stringy & value, int count)
{
    for (int i = 0; i < count; ++i)
        std::cout << value.str << '\n';
}

void show(const char * str, int count)
{
    for (int i = 0; i < count; ++i)
        std::cout << str << '\n';
}

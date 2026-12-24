#include "match.h"

const char* match(const char* s, char ch)
{
    while (*s != '\0' && *s != ch)
        ++s;
    return *s == ch ? s : nullptr;
}

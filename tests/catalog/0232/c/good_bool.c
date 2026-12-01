#include <stdbool.h>

#define KIND(x) _Generic((x), bool: 1, char: 2, default: 0)

int kinds(char letter)
{
    return KIND((bool)true) + KIND(letter);
}

#include <stdbool.h>

#define KIND(x) _Generic((x), bool: 1, char: 2, int: 3, default: 0)

enum colour { RED, GREEN };

int kinds(int left, int right, char letter, enum colour shade)
{
    return KIND(left < right) + KIND('a') + KIND(letter) + KIND(RED) + (int)shade;
}

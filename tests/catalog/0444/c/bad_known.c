#include <limits.h>

int area(void)
{
    int side = 65536;
    return side * side;
}

int negate(void)
{
    int lowest = INT_MIN;
    return -lowest;
}

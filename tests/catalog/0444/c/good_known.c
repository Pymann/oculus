#include <limits.h>

long long wide_area(void)
{
    long long side = 65536;
    return side * side;
}

unsigned int wrap(void)
{
    unsigned int big = UINT_MAX;
    return big + 1U;
}

int lowest(void)
{
    return -INT_MAX - 1;
}

int step(int reset)
{
    int value = INT_MAX;
    if (reset != 0) {
        value = 0;
    }
    return value + (reset != 0);
}

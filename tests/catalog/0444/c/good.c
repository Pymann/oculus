#include <limits.h>

int next(int value)
{
    if (value < INT_MAX) {
        return value + 1;
    }
    return value;
}

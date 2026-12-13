#include <limits.h>

int branch_next(int saturate)
{
    int value = 100;
    if (saturate != 0) {
        value = INT_MAX;
    }
    return value + 1;
}

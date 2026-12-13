#include <limits.h>

int checked_add(int left, int right, int *sum)
{
    if (((right > 0) && (left > (INT_MAX - right))) ||
        ((right < 0) && (left < (INT_MIN - right)))) {
        return 0;
    }
    *sum = left + right;
    return 1;
}

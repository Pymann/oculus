#include <string.h>

int ints_same(const int left[4], const int right[4])
{
    return memcmp(left, right, 4U * sizeof left[0]) == 0;
}

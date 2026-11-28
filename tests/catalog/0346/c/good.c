#include <stddef.h>

static int pick(int value)
{
    const int *first = NULL;
    int second = value;
    first = &second;
    return *first;
}

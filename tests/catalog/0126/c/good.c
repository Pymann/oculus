#include <string.h>

int store(int value);

static int save(int value, char *copy)
{
    const int stored = store(value);
    (void)store(0);
    memcpy(copy, "x", 2U);   /* returns its argument: ignorable */
    return stored;
}

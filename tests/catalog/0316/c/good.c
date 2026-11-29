#include <stdio.h>

static inline int square(int value)
{
    return value * value;
}

#define TRACE(text) (void)printf("%s:%d %s\n", __FILE__, __LINE__, (text))

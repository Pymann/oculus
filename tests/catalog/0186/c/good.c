#include <stdalign.h>

static int counter(void)
{
    alignas(16) int value = 0;
    return value;
}

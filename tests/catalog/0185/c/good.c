#include <stdalign.h>

static int counter(void)
{
    alignas(8) int value = 0;
    return value;
}

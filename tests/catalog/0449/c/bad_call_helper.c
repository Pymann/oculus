#include <stdlib.h>

struct helper_range {
    long low;
    long high;
};

static void *allocate_bytes(size_t size)
{
    return malloc(size);
}

struct helper_range *helper_new_range(void)
{
    struct helper_range *range = allocate_bytes(sizeof range);
    return range;
}

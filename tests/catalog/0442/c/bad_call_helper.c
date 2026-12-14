#include <stdlib.h>
#include <string.h>

static size_t helper_bytes(size_t count)
{
    return count * 24U;
}

void helper_clear(void *records, size_t count)
{
    (void)memset(records, 0, helper_bytes(count));
}

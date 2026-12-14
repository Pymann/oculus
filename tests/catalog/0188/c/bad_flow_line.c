#include <stdatomic.h>

int line_next(void)
{
    atomic_int hits;
    return atomic_fetch_add(&hits, 1);
}

#include <stdatomic.h>

static atomic_int total_hits;

int static_hits(void)
{
    static atomic_int local_hits;
    atomic_fetch_add(&local_hits, 1);
    return atomic_load(&total_hits) + atomic_load(&local_hits);
}

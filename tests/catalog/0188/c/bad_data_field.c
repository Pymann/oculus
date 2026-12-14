#include <stdatomic.h>

struct stats {
    atomic_long hits;
    atomic_long misses;
};

long field_hits(void)
{
    struct stats current;
    atomic_init(&current.misses, 0);
    return atomic_load(&current.hits);
}

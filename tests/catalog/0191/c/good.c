#include <stdatomic.h>

struct pair { int first; int second; };

static int first_of(const _Atomic struct pair *shared)
{
    const struct pair copy = atomic_load(shared);
    return copy.first;
}

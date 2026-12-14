#include <limits.h>

struct field_counter {
    int hits;
};

int field_next_hits(void)
{
    struct field_counter counter = { INT_MAX };
    return counter.hits + 1;
}

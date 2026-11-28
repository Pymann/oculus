#include <stddef.h>

#define POOL_SIZE 64U

struct pool {
    int items[POOL_SIZE];
    size_t used;
};

static int *make_buffer(struct pool *pool, size_t count)
{
    int *result = NULL;
    if (count <= (POOL_SIZE - pool->used)) {
        result = &pool->items[pool->used];
        pool->used += count;
    }
    return result;
}

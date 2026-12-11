#include "pool.h"

#include <stdlib.h>

pool *pool_new(size_t capacity)
{
    pool *p = (pool *)malloc(sizeof(pool));
    if (p == NULL) {
        return NULL;
    }
    p->slots = (int *)calloc(capacity > 0 ? capacity : 1, sizeof(int));
    p->capacity = capacity;
    p->used = 0;
    return p;
}

void pool_free(pool *p)
{
    if (p != NULL) {
        free(p->slots);
        free(p);
    }
}

int pool_add(pool *p, int value)
{
    if (p == NULL) {
        return -1;
    }
    if (p->used >= p->capacity) {
        return -1;
    }
    p->slots[p->used] = value;
    p->used++;
    return (int)p->used;
}

int pool_check(int code)
{
    if (code < 0) {
        exit(3);
    }
    return code;
}

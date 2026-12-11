/* A pool with a factory and a release function (C), and a store whose
 * constructor needs a pool (C++), for the testgen fixture and factory checks. */
#ifndef POOL_H
#define POOL_H

#include <stddef.h>

typedef struct pool {
    int *slots;
    size_t capacity;
    size_t used;
} pool;

#ifdef __cplusplus
extern "C" {
#endif

pool *pool_new(size_t capacity);
void pool_free(pool *p);
/* Adds `value`; -1 when the pool is full. */
int pool_add(pool *p, int value);
/* Ends the process with exit code 3 for a negative code. */
int pool_check(int code);

#ifdef __cplusplus
}
#endif

#endif

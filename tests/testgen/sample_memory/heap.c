/* Sample for the memory mode of oculus testgen (tests/testgen/run_testgen.sh). */
#include "heap.h"

#include <stdlib.h>
#include <string.h>

/* Clean: allocates, sums and frees. */
int heap_sum(int count)
{
    int *items;
    int total = 0;
    int idx;
    if (count <= 0 || count > 64) {
        return 0;
    }
    items = (int *)malloc(sizeof(int) * (size_t)count);
    if (items == NULL) {
        return -1;
    }
    for (idx = 0; idx < count; idx++) {
        items[idx] = idx;
        total += items[idx];
    }
    free(items);
    return total;
}

/* Leaks its block when count is above 2. */
int heap_keep(int count)
{
    char *block = (char *)malloc(16);
    if (block == NULL) {
        return -1;
    }
    block[0] = (char)count;
    if (count > 2) {
        return 1;
    }
    free(block);
    return 0;
}

/* Frees its block twice for code 7. */
int heap_twice(int code)
{
    char *block = (char *)malloc(8);
    char *volatile again = block;
    if (block == NULL) {
        return -1;
    }
    free(block);
    if (code == 7) {
        free(again);
        return 1;
    }
    return 0;
}

/* Writes 12 bytes into a block of 8 when count is above 8. */
int heap_fill(int count)
{
    char *block = (char *)malloc(8);
    size_t size = count > 8 ? 12 : 8;
    if (block == NULL) {
        return -1;
    }
    memset(block, 0, size);
    free(block);
    return (int)size;
}

/* Handles a failed allocation. */
int heap_checked(int value)
{
    int *cell = (int *)malloc(sizeof(int));
    int out;
    if (cell == NULL) {
        return -1;
    }
    *cell = value;
    out = *cell > 0;
    free(cell);
    return out;
}

/* Does not check the allocation. */
int heap_unchecked(int value)
{
    volatile int *cell = (volatile int *)malloc(sizeof(int));
    int out;
    *cell = value;
    out = *cell > 0;
    free((void *)cell);
    return out;
}

/* Returns a block the caller owns (with a second block it points to): no
 * leak. */
char *heap_label(int value)
{
    char **pair = (char **)malloc(sizeof(char *) * 2);
    if (pair == NULL) {
        return NULL;
    }
    pair[0] = (char *)malloc(4);
    pair[1] = NULL;
    if (pair[0] != NULL) {
        pair[0][0] = (char)('0' + (value & 7));
        pair[0][1] = '\0';
    }
    return (char *)pair;
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the two tests agree: the block is read after it was released */
int after_free(int *values, int owned)
{
    int first = 0;
    if (owned) {
        free(values);
    }
    if (owned) {
        first = values[0];
    }
    return first;
}

/* released through the copy, read through the original */
long through_copy(long *values)
{
    long *view = values;
    free(view);
    return values[0];
}

/* realloc that succeeded released the old block */
int after_realloc(int *items, size_t count)
{
    int *bigger = realloc(items, count * sizeof *items);
    if (bigger != NULL) {
        return items[0];
    }
    return -1;
}

/* released on one branch only: the other one leaves with the block */
int leak_on_branch(size_t size, int verbose)
{
    unsigned char *block = malloc(size);
    if (block == NULL) {
        return -1;
    }
    (void)memset(block, 0, size);
    if (verbose) {
        free(block);
    }
    return 0;
}

/* control runs off the end with the stream still open */
void leak_at_end(const char *path)
{
    FILE *input = fopen(path, "r");
    if (input != NULL) {
        (void)fgetc(input);
    }
}

/* nothing to report below */
int released_by_copy(int count)
{
    int *values = malloc((size_t)4 * sizeof *values);
    int *cursor;
    if (values == NULL) {
        return -1;
    }
    cursor = values;
    cursor[0] = count;
    free(cursor);
    return 0;
}

static int *cache;

int handed_on(size_t count, FILE **result, const char *path)
{
    int *values = calloc(count, sizeof *values);
    FILE *input = fopen(path, "r");
    if (values == NULL || input == NULL) {
        free(values);
        if (input != NULL) {
            (void)fclose(input);
        }
        return -1;
    }
    cache = values;
    *result = input;
    return 0;
}

int freed_other_path(int *values, int done)
{
    if (done) {
        free(values);
    }
    if (!done) {
        return values[0];
    }
    return 0;
}

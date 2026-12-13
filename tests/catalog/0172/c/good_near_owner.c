#include <stdio.h>
#include <stdlib.h>

int owner_open(const char *path, FILE **result)
{
    FILE *input = fopen(path, "r");
    if (input == NULL) {
        return -1;
    }
    *result = input;   /* handed to the caller through the parameter */
    return 0;
}

static int *cache;

int owner_prepare(size_t count)
{
    int *values = calloc(count, sizeof *values);
    if (values == NULL) {
        return -1;
    }
    cache = values;    /* stored in an object that outlives the function */
    return 0;
}

#include <assert.h>
#include <stdlib.h>

int *make(void)
{
    int *value = malloc(sizeof *value);
    if (value != NULL) {
        *value = 0;
    }
    return value;
}

int read(const int *value)
{
    assert(value != NULL);
    return *value;
}

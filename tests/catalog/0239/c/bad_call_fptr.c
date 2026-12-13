#include <stdlib.h>
#include <string.h>

void fptr_clear(size_t size)
{
    void *(*allocate)(size_t) = malloc;
    char *area = allocate(size);
    (void)memset(area, 0, size);
    free(area);
}

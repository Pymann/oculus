#include <stdlib.h>
#include <string.h>

int corr_fill(size_t size, int verbose)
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

#include <stdlib.h>

double *xfile_new_block_a(void);

double *xfile_new_block_b(void)
{
    return aligned_alloc(128U, 512U);
}

double *xfile_grow_a(size_t count)
{
    double *block = xfile_new_block_a();
    if (block == NULL) {
        return NULL;
    }
    return realloc(block, count * sizeof *block);
}

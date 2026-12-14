#include <stdlib.h>

double *xfile_new_block_b(void);

double *xfile_new_block_a(void)
{
    return aligned_alloc(64U, 512U);
}

double *xfile_grow_b(size_t count)
{
    double *block = xfile_new_block_b();
    if (block == NULL) {
        return NULL;
    }
    return realloc(block, count * sizeof *block);
}

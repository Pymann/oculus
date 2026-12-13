#include <stdatomic.h>

int xfile_peek(atomic_int *value);

int xfile_use(void)
{
    atomic_int ready;
    return xfile_peek(&ready);
}

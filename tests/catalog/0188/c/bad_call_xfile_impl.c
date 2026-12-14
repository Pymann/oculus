#include <stdatomic.h>

int xfile_peek(atomic_int *value)
{
    return atomic_load(value);
}

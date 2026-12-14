#include <stdatomic.h>

int store_start(int value)
{
    atomic_int level;
    atomic_store(&level, value);
    return atomic_load(&level);
}

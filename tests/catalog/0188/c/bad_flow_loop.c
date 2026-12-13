#include <stdatomic.h>

int loop_start(int rounds)
{
    atomic_int level;
    for (int index = 0; index < rounds; index++) {
        atomic_init(&level, index);
    }
    return atomic_load(&level);
}

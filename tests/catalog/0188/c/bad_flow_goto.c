#include <stdatomic.h>

int goto_start(int skip)
{
    atomic_int state;
    if (skip) {
        goto done;
    }
    atomic_store(&state, 1);
done:
    return atomic_load(&state);
}

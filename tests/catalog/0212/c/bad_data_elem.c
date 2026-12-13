#include <threads.h>
#include <time.h>

#define SLOT_COUNT 4

static mtx_t slot_locks[SLOT_COUNT];
static int slot_values[SLOT_COUNT];

int elem_setup(void)
{
    int index;
    for (index = 0; index < SLOT_COUNT; ++index) {
        if (mtx_init(&slot_locks[index], mtx_plain) != thrd_success) {
            return -1;
        }
    }
    return 0;
}

int elem_store(int index, int value, const struct timespec *until)
{
    if (mtx_timedlock(&slot_locks[index], until) != thrd_success) {
        return -1;
    }
    slot_values[index] = value;
    (void)mtx_unlock(&slot_locks[index]);
    return 0;
}

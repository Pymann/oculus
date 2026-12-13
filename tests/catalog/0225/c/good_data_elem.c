#include <threads.h>

static cnd_t elem_changed[2];
static mtx_t elem_locks[2];
static int elem_ready[2];

void elem_wait_first(void)
{
    (void)mtx_lock(&elem_locks[0]);
    while (elem_ready[0] == 0) {
        (void)cnd_wait(&elem_changed[0], &elem_locks[0]);
    }
    (void)mtx_unlock(&elem_locks[0]);
}

void elem_wait_second(void)
{
    (void)mtx_lock(&elem_locks[1]);
    while (elem_ready[1] == 0) {
        (void)cnd_wait(&elem_changed[1], &elem_locks[1]);
    }
    (void)mtx_unlock(&elem_locks[1]);
}

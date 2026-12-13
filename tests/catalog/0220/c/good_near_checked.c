#include <stdio.h>
#include <threads.h>

static int total;

int checked_add(int amount)
{
    mtx_t lock;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        (void)fputs("cannot create lock\n", stderr);
        return -1;
    }
    (void)mtx_lock(&lock);
    total += amount;
    (void)mtx_unlock(&lock);
    mtx_destroy(&lock);
    return 0;
}

#include <stdio.h>
#include <threads.h>

static int total;

void failed_add(int amount)
{
    mtx_t lock;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        (void)fputs("cannot create lock\n", stderr);
    }
    (void)mtx_lock(&lock);
    total += amount;
    (void)mtx_unlock(&lock);
    mtx_destroy(&lock);
}

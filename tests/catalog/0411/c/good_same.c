#include <threads.h>

static mtx_t lock;
static cnd_t filled;
static int items;

int take(void)
{
    (void)mtx_lock(&lock);
    while (items == 0) {
        (void)cnd_wait(&filled, &lock);
    }
    items--;
    (void)mtx_unlock(&lock);
    return 1;
}

void put(void)
{
    (void)mtx_lock(&lock);
    items++;
    (void)cnd_signal(&filled);
    (void)mtx_unlock(&lock);
}

#include <threads.h>

struct shared_box {
    mtx_t lock;
    int value;
};

static struct shared_box box;

static int fill(void *argument)
{
    (void)argument;
    (void)mtx_lock(&box.lock);
    box.value = 42;
    (void)mtx_unlock(&box.lock);
    return 0;
}

int field_run(void)
{
    thrd_t filler;
    if (mtx_init(&box.lock, mtx_plain) != thrd_success) {
        return -1;
    }
    if (thrd_create(&filler, fill, NULL) == thrd_success) {
        mtx_destroy(&box.lock);
        (void)thrd_join(filler, NULL);
        return 0;
    }
    mtx_destroy(&box.lock);
    return -1;
}

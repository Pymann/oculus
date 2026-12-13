#include <threads.h>

struct channel {
    mtx_t lock;
    cnd_t ready;
    int count;
};

int field_send_one(void)
{
    struct channel channel;
    if (mtx_init(&channel.lock, mtx_plain) != thrd_success) {
        return -1;
    }
    (void)mtx_lock(&channel.lock);
    channel.count = 1;
    (void)cnd_signal(&channel.ready);
    (void)mtx_unlock(&channel.lock);
    mtx_destroy(&channel.lock);
    return 0;
}

#include <threads.h>

enum wake_policy { WAKE_NONE, WAKE_ONE, WAKE_ALL };

static mtx_t queue_lock;
static cnd_t queue_ready;
static int queue_items;

int switch_setup(enum wake_policy policy)
{
    if (mtx_init(&queue_lock, mtx_plain) != thrd_success) {
        return -1;
    }
    switch (policy) {
    case WAKE_ONE:
    case WAKE_ALL:
        if (cnd_init(&queue_ready) != thrd_success) {
            return -1;
        }
        break;
    default:
        break;
    }
    (void)mtx_lock(&queue_lock);
    queue_items = 0;
    (void)cnd_broadcast(&queue_ready);
    (void)mtx_unlock(&queue_lock);
    return 0;
}

#include <threads.h>

struct counter {
    mtx_t lock;
    int value;
};

static int take(struct counter *counter)
{
    int result = -1;
    if (mtx_trylock(&counter->lock) == thrd_success) {
        if (counter->value != 0) {
            counter->value--;
            result = 0;
        }
        (void)mtx_unlock(&counter->lock);
    }
    return result;
}

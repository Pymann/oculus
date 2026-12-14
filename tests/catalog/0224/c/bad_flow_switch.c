#include <threads.h>

static mtx_t switch_lock;
static int switch_count;

void switch_apply(int command)
{
    switch (command) {
    case 1:
        (void)mtx_lock(&switch_lock);
        switch_count = 0;
        /* fall through */
    case 2:
        (void)mtx_lock(&switch_lock);
        switch_count++;
        (void)mtx_unlock(&switch_lock);
        break;
    default:
        break;
    }
}

#include <threads.h>

static mtx_t switch_lock;
static int switch_state;

int switch_apply(int command)
{
    (void)mtx_lock(&switch_lock);
    switch (command) {
    case 0:
        switch_state = 0;
        break;
    case 1:
        switch_state++;
        break;
    default:
        return -1;
    }
    (void)mtx_unlock(&switch_lock);
    return 0;
}

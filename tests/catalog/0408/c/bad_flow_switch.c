#include <threads.h>

static mtx_t switch_users;
static mtx_t switch_groups;

void switch_apply(int command)
{
    switch (command) {
    case 1:
        (void)mtx_lock(&switch_users);
        (void)mtx_lock(&switch_groups);
        (void)mtx_unlock(&switch_groups);
        (void)mtx_unlock(&switch_users);
        break;
    case 2:
        (void)mtx_lock(&switch_groups);
        (void)mtx_lock(&switch_users);
        (void)mtx_unlock(&switch_users);
        (void)mtx_unlock(&switch_groups);
        break;
    default:
        break;
    }
}

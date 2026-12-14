#include <threads.h>

static mtx_t loop_lock;
static int loop_items[16];

int loop_find(int wanted)
{
    int index;
    int found = -1;
    for (index = 0; index < 16; ++index) {
        (void)mtx_lock(&loop_lock);
        if (loop_items[index] == wanted) {
            found = index;
            break;
        }
        (void)mtx_unlock(&loop_lock);
    }
    return found;
}

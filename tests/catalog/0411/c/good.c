#include <threads.h>

static mtx_t lock;
static cnd_t changed;
static int turn;

void wait_turn(int mine)
{
    (void)mtx_lock(&lock);
    while (turn != mine) {
        (void)cnd_wait(&changed, &lock);
    }
    turn++;
    (void)cnd_broadcast(&changed);
    (void)mtx_unlock(&lock);
}

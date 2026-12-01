#include <threads.h>

static cnd_t changed;
static mtx_t first;
static mtx_t second;
static int ready;

void wait_first(void)
{
    (void)mtx_lock(&first);
    while (ready == 0) {
        (void)cnd_wait(&changed, &first);
    }
    (void)mtx_unlock(&first);
}

void wait_second(void)
{
    (void)mtx_lock(&second);
    while (ready == 0) {
        (void)cnd_wait(&changed, &second);
    }
    (void)mtx_unlock(&second);
}

#include <threads.h>

static mtx_t try_front;
static mtx_t try_back;

void try_forward(void)
{
    (void)mtx_lock(&try_front);
    (void)mtx_lock(&try_back);
    (void)mtx_unlock(&try_back);
    (void)mtx_unlock(&try_front);
}

void try_backward(void)
{
    for (;;) {
        (void)mtx_lock(&try_back);
        if (mtx_trylock(&try_front) == thrd_success) {   /* never waits */
            break;
        }
        (void)mtx_unlock(&try_back);
        thrd_yield();
    }
    (void)mtx_unlock(&try_front);
    (void)mtx_unlock(&try_back);
}

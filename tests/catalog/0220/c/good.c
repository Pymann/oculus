#include <threads.h>

static mtx_t lock;

void enter(void)
{
    (void)mtx_lock(&lock);
    (void)mtx_unlock(&lock);
}

int main(void)
{
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return 1;
    }
    enter();
    mtx_destroy(&lock);
    return 0;
}

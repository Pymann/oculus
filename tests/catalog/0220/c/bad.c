#include <threads.h>

static mtx_t lock;

void enter(void)
{
    (void)mtx_lock(&lock);
    (void)mtx_unlock(&lock);
}

int main(void)
{
    enter();
    return 0;
}

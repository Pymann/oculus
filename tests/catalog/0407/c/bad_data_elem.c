#include <threads.h>

static int elem_work(void *argument)
{
    return *(const int *)argument;
}

void elem_start_all(void)
{
    int slots[4] = { 0, 1, 2, 3 };
    int index;
    for (index = 0; index < 4; index++) {
        thrd_t worker;
        if (thrd_create(&worker, elem_work, &slots[index]) == thrd_success) {
            (void)thrd_detach(worker);
        }
    }
}

#include <threads.h>

static int loop_good_work(void *argument)
{
    return *(const int *)argument;
}

void loop_good_start_all(void)
{
    thrd_t workers[4];
    int idents[4];
    int count = 0;
    int index;
    for (index = 0; index < 4; index++) {
        idents[index] = index;
        if (thrd_create(&workers[count], loop_good_work, &idents[index]) == thrd_success) {
            count++;
        }
    }
    for (index = 0; index < count; index++) {
        (void)thrd_join(workers[index], NULL);
    }
}

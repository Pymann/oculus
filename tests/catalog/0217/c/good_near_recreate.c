#include <threads.h>

static int work(void *argument) { (void)argument; return 0; }

int recreate_run(int rounds)
{
    thrd_t worker;
    int round;
    for (round = 0; round < rounds; ++round) {
        if (thrd_create(&worker, work, NULL) != thrd_success) {
            return -1;
        }
        (void)thrd_join(worker, NULL);
    }
    return 0;
}

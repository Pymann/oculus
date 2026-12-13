#include <threads.h>

static int work(void *argument) { (void)argument; return 0; }

static int rounds_done;

int loop_run(int rounds)
{
    thrd_t helper;
    int round;
    if (thrd_create(&helper, work, NULL) != thrd_success) {
        return -1;
    }
    for (round = 0; round < rounds; ++round) {
        rounds_done++;
        (void)thrd_join(helper, NULL);
    }
    return 0;
}

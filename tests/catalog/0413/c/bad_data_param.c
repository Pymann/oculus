#include <stdlib.h>
#include <threads.h>

static int param_work(void *argument)
{
    int *cell = argument;
    *cell += 1;
    return 0;
}

int param_run(void)
{
    thrd_t worker;
    int result;
    int *cell = malloc(sizeof *cell);
    if (cell == NULL) {
        return -1;
    }
    *cell = 0;   /* before the thread exists */
    (void)thrd_create(&worker, param_work, cell);
    *cell += 2;
    (void)thrd_join(worker, NULL);
    result = *cell;
    free(cell);
    return result;
}

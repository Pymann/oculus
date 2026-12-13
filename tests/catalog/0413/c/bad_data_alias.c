#include <stdio.h>
#include <threads.h>

static int alias_level;

static int alias_work(void *argument)
{
    int *target = &alias_level;
    (void)argument;
    *target = 7;
    return 0;
}

void alias_run(void)
{
    thrd_t worker;
    (void)thrd_create(&worker, alias_work, NULL);
    printf("%d\n", alias_level);
    (void)thrd_join(worker, NULL);
}

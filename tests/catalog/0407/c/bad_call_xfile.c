#include <threads.h>

int xfile_spawn_detached(thrd_start_t function, void *argument);

static int xfile_work(void *argument)
{
    return *(const int *)argument;
}

int xfile_start(void)
{
    int value = 5;
    return xfile_spawn_detached(xfile_work, &value);
}

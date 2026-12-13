#include <threads.h>

int xfile_spawn_detached(thrd_start_t function, void *argument)
{
    thrd_t worker;
    int result = thrd_create(&worker, function, argument);
    if (result == thrd_success) {
        result = thrd_detach(worker);
    }
    return result;
}

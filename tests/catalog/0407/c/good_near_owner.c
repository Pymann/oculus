#include <stdlib.h>
#include <threads.h>

static int owner_work(void *argument)
{
    int *value = argument;
    int result = *value;
    free(value);
    return result;
}

void owner_start(int input)
{
    int *value = malloc(sizeof *value);
    thrd_t worker;
    if (value == NULL) {
        return;
    }
    *value = input;
    if (thrd_create(&worker, owner_work, value) == thrd_success) {
        (void)thrd_detach(worker);
    } else {
        free(value);
    }
}

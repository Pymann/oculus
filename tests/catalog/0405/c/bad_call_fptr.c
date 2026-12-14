#include <threads.h>

struct fptr_bits { unsigned int north : 1; unsigned int south : 1; };

static struct fptr_bits fptr_state;

static int fptr_north(void *argument)
{
    (void)argument;
    fptr_state.north = 1U;
    return 0;
}

static int fptr_south(void *argument)
{
    (void)argument;
    fptr_state.south = 1U;
    return 0;
}

static const thrd_start_t fptr_entries[2] = { fptr_north, fptr_south };

void fptr_run(void)
{
    thrd_t threads[2];
    int i;
    for (i = 0; i < 2; i++) {
        (void)thrd_create(&threads[i], fptr_entries[i], NULL);
    }
    for (i = 0; i < 2; i++) {
        (void)thrd_join(threads[i], NULL);
    }
}

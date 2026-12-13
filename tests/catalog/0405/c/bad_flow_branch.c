#include <threads.h>

struct branch_flags { unsigned int error : 1; unsigned int eof : 1; };

static struct branch_flags branch_state;

static int branch_reader(void *argument)
{
    const int *status = argument;
    if (*status < 0) {
        branch_state.error = 1U;
    }
    return 0;
}

static int branch_scanner(void *argument)
{
    const int *status = argument;
    if (*status == 0) {
        branch_state.eof = 1U;
    }
    return 0;
}

void branch_run(int *first, int *second)
{
    thrd_t a;
    thrd_t b;
    (void)thrd_create(&a, branch_reader, first);
    (void)thrd_create(&b, branch_scanner, second);
    (void)thrd_join(a, NULL);
    (void)thrd_join(b, NULL);
}

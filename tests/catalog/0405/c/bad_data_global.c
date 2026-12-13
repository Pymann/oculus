#include <threads.h>

struct global_mode { unsigned int verbose : 1; unsigned int quiet : 1; };

struct global_mode global_mode_bits;

static int global_set_verbose(void *argument)
{
    (void)argument;
    global_mode_bits.verbose = 1U;
    return 0;
}

static int global_set_quiet(void *argument)
{
    (void)argument;
    global_mode_bits.quiet = 1U;
    return 0;
}

void global_run(void)
{
    thrd_t a;
    thrd_t b;
    (void)thrd_create(&a, global_set_verbose, NULL);
    (void)thrd_create(&b, global_set_quiet, NULL);
    (void)thrd_join(a, NULL);
    (void)thrd_join(b, NULL);
}

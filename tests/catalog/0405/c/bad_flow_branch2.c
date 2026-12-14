#include <threads.h>

struct branch2_bits { unsigned int left_done : 1; unsigned int right_done : 1; };

static struct branch2_bits branch2_state;

static int branch2_half(void *argument)
{
    if (argument != NULL) {
        branch2_state.left_done = 1U;
    } else {
        branch2_state.right_done = 1U;
    }
    return 0;
}

void branch2_run(void)
{
    static int marker;
    thrd_t left;
    thrd_t right;
    (void)thrd_create(&left, branch2_half, &marker);
    (void)thrd_create(&right, branch2_half, NULL);
    (void)thrd_join(left, NULL);
    (void)thrd_join(right, NULL);
}

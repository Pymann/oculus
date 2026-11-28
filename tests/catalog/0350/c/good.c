#include <stdatomic.h>

static void barrier(void)
{
    atomic_signal_fence(memory_order_seq_cst);
}

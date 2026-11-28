#include <stdatomic.h>

static void request_stop(atomic_bool *stop_requested)
{
    atomic_store(stop_requested, 1);
}

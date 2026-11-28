#include <stdatomic.h>
#include <threads.h>

/* The shared state is passed in, so the waits below work on one object. */
struct shared {
    mtx_t lock;
    cnd_t changed;
    int ready;
    atomic_int counter;
};

/* A condition wait is retried until its predicate holds. */
static void wait_ready(struct shared *state)
{
    (void)mtx_lock(&state->lock);
    while (state->ready == 0) {
        (void)cnd_wait(&state->changed, &state->lock);
    }
    (void)mtx_unlock(&state->lock);
}

/* A weak compare-exchange may fail spuriously: it is retried in a loop. */
static void increment(struct shared *state)
{
    int expected = atomic_load(&state->counter);
    while (!atomic_compare_exchange_weak(&state->counter, &expected, expected + 1)) {
    }
}

/* A strong compare-exchange may stand alone. */
static int claim(struct shared *state)
{
    int expected = 0;
    return atomic_compare_exchange_strong(&state->counter, &expected, 1);
}

#include <threads.h>

struct ghelper_flags { unsigned int ready : 1; unsigned int done : 1; };

static struct ghelper_flags ghelper_state;
static mtx_t ghelper_lock;

static void ghelper_set_ready(void)
{
    ghelper_state.ready = 1U;   /* the only caller holds ghelper_lock */
}

static int ghelper_producer(void *argument)
{
    (void)argument;
    (void)mtx_lock(&ghelper_lock);
    ghelper_set_ready();
    (void)mtx_unlock(&ghelper_lock);
    return 0;
}

static int ghelper_consumer(void *argument)
{
    (void)argument;
    (void)mtx_lock(&ghelper_lock);
    ghelper_state.done = 1U;
    (void)mtx_unlock(&ghelper_lock);
    return 0;
}

void ghelper_run(void)
{
    thrd_t a;
    thrd_t b;
    if (mtx_init(&ghelper_lock, mtx_plain) != thrd_success) {
        return;
    }
    (void)thrd_create(&a, ghelper_producer, NULL);
    (void)thrd_create(&b, ghelper_consumer, NULL);
    (void)thrd_join(a, NULL);
    (void)thrd_join(b, NULL);
    mtx_destroy(&ghelper_lock);
}

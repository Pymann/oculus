#include <threads.h>

static mtx_t ghelper_lock;
static cnd_t ghelper_ready;
static int ghelper_items;

static void ghelper_await_item(void)
{
    while (ghelper_items == 0) {
        (void)cnd_wait(&ghelper_ready, &ghelper_lock);
    }
}

void ghelper_consume(void)
{
    (void)mtx_lock(&ghelper_lock);
    ghelper_await_item();
    ghelper_items--;
    (void)mtx_unlock(&ghelper_lock);
}

void ghelper_consume_two(void)
{
    (void)mtx_lock(&ghelper_lock);
    ghelper_await_item();
    ghelper_items--;
    ghelper_await_item();
    ghelper_items--;
    (void)mtx_unlock(&ghelper_lock);
}

void ghelper_produce(void)
{
    (void)mtx_lock(&ghelper_lock);
    ghelper_items++;
    (void)cnd_signal(&ghelper_ready);
    (void)mtx_unlock(&ghelper_lock);
}

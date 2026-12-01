#include <threads.h>

static cnd_t filled;
static cnd_t drained;
static mtx_t input;
static mtx_t output;
static int items;

void wait_filled(void)
{
    (void)mtx_lock(&input);
    while (items == 0) {
        (void)cnd_wait(&filled, &input);
    }
    (void)mtx_unlock(&input);
}

void wait_drained(void)
{
    (void)mtx_lock(&output);
    while (items != 0) {
        (void)cnd_wait(&drained, &output);
    }
    (void)mtx_unlock(&output);
}

void wait_again(void)
{
    (void)mtx_lock(&input);
    while (items == 0) {
        (void)cnd_wait(&filled, &input);
    }
    (void)mtx_unlock(&input);
}

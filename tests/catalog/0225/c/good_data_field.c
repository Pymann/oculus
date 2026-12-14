#include <threads.h>

struct field_channel {
    cnd_t changed;
    mtx_t lock;
    int count;
};

static struct field_channel field_input;
static struct field_channel field_output;

static void field_wait(struct field_channel *channel)
{
    (void)mtx_lock(&channel->lock);
    while (channel->count == 0) {
        (void)cnd_wait(&channel->changed, &channel->lock);
    }
    (void)mtx_unlock(&channel->lock);
}

void field_wait_input(void)
{
    (void)mtx_lock(&field_input.lock);
    while (field_input.count == 0) {
        (void)cnd_wait(&field_input.changed, &field_input.lock);
    }
    (void)mtx_unlock(&field_input.lock);
}

void field_wait_output(void)
{
    field_wait(&field_output);
}

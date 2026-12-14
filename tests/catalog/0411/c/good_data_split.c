#include <threads.h>

#define SPLIT_CAPACITY 4

static mtx_t split_lock;
static cnd_t split_not_full;    /* waited on by producers only */
static cnd_t split_not_empty;   /* waited on by consumers only */
static int split_count;

void split_put(void)
{
    (void)mtx_lock(&split_lock);
    while (split_count == SPLIT_CAPACITY) {
        (void)cnd_wait(&split_not_full, &split_lock);
    }
    split_count++;
    (void)cnd_signal(&split_not_empty);
    (void)mtx_unlock(&split_lock);
}

void split_take(void)
{
    (void)mtx_lock(&split_lock);
    while (split_count == 0) {
        (void)cnd_wait(&split_not_empty, &split_lock);
    }
    split_count--;
    (void)cnd_signal(&split_not_full);
    (void)mtx_unlock(&split_lock);
}

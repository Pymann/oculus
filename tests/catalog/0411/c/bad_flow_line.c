#include <threads.h>

#define LINE_CAPACITY 4

static mtx_t line_lock;
static cnd_t line_changed;   /* one variable for "not empty" and "not full" */
static int line_count;

void line_put(void)
{
    (void)mtx_lock(&line_lock);
    while (line_count == LINE_CAPACITY) {
        (void)cnd_wait(&line_changed, &line_lock);
    }
    line_count++;
    (void)cnd_signal(&line_changed);   /* may wake another producer */
    (void)mtx_unlock(&line_lock);
}

void line_take(void)
{
    (void)mtx_lock(&line_lock);
    while (line_count == 0) {
        (void)cnd_wait(&line_changed, &line_lock);
    }
    line_count--;
    (void)cnd_signal(&line_changed);   /* may wake another consumer */
    (void)mtx_unlock(&line_lock);
}

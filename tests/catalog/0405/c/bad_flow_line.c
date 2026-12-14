#include <threads.h>

struct line_status { unsigned int loaded : 1; unsigned int dirty : 1; };

static struct line_status line_state;

static int line_loader(void *argument)
{
    (void)argument;
    line_state.loaded = 1U;
    return 0;
}

void line_run(void)
{
    thrd_t loader;
    if (thrd_create(&loader, line_loader, NULL) != thrd_success) {
        return;
    }
    line_state.dirty = 1U;   /* the main thread, while line_loader runs */
    (void)thrd_join(loader, NULL);
}

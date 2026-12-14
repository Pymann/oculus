#include <threads.h>

static mtx_t goto_lock;
static int goto_tokens;

int goto_take(int attempts)
{
again:
    (void)mtx_lock(&goto_lock);
    if (goto_tokens == 0 && attempts-- > 0) {
        goto again;
    }
    if (goto_tokens > 0) {
        goto_tokens--;
    }
    (void)mtx_unlock(&goto_lock);
    return attempts;
}

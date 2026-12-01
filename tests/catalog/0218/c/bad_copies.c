#include <string.h>
#include <threads.h>

static mtx_t first;
static mtx_t second;

void copies(thrd_t worker, thrd_t other)
{
    mtx_t copy = first;
    second = first;
    memset(&first, 0, sizeof(first));
    if (worker != other) {
        (void)copy;
    }
}

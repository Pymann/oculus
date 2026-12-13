#include <threads.h>

static mtx_t early_lock;
static int early_hits;

void early_count(void)
{
    if (mtx_trylock(&early_lock) != thrd_success) {
        early_hits = -1;   /* missing return */
    }
    early_hits++;
    (void)mtx_unlock(&early_lock);
}

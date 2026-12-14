#include <threads.h>

static tss_t branch_key;

int branch_start(int per_thread, void *session)
{
    if (per_thread != 0) {
        if (tss_create(&branch_key, NULL) != thrd_success) {
            return -1;
        }
    }
    return tss_set(branch_key, session);   /* never created when per_thread == 0 */
}

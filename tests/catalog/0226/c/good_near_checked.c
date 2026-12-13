#include <threads.h>

static tss_t checked_key;

int checked_start(void *session)
{
    if (tss_create(&checked_key, NULL) != thrd_success) {
        return -1;
    }
    return tss_set(checked_key, session);
}

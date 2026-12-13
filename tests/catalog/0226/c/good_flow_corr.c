#include <threads.h>

static tss_t corr_key;

void *corr_run(int per_thread, void *session)
{
    int created = 0;
    if (per_thread != 0) {
        created = (tss_create(&corr_key, NULL) == thrd_success);
    }
    /* ... */
    if (created != 0) {
        (void)tss_set(corr_key, session);
        session = tss_get(corr_key);
        tss_delete(corr_key);
    }
    return session;
}

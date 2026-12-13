#include <threads.h>

static tss_t retry_key;

int retry_start(void *session)
{
    int tries;
    for (tries = 0; tries < 3; tries++) {
        if (tss_create(&retry_key, NULL) == thrd_success) {
            return tss_set(retry_key, session);
        }
    }
    return -1;   /* the key is not used when every attempt failed */
}

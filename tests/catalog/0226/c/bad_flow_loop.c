#include <threads.h>

static tss_t loop_key;

int loop_start(void *session)
{
    int tries;
    for (tries = 0; tries < 3; tries++) {
        if (tss_create(&loop_key, NULL) == thrd_success) {
            break;
        }
    }
    /* reached after three failed attempts as well */
    return tss_set(loop_key, session);
}

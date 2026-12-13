#include <threads.h>

static tss_t switch_key;

enum switch_mode { SWITCH_SHARED, SWITCH_PRIVATE, SWITCH_DEBUG };

void *switch_start(enum switch_mode mode, void *session)
{
    switch (mode) {
    case SWITCH_PRIVATE:
        if (tss_create(&switch_key, NULL) != thrd_success) {
            return NULL;
        }
        (void)tss_set(switch_key, session);
        break;
    case SWITCH_DEBUG:
        break;   /* forgot to create the key */
    default:
        return session;
    }
    return tss_get(switch_key);
}

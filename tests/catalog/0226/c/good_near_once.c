#include <threads.h>

static tss_t once_key;
static int once_created;
static once_flag once_guard = ONCE_FLAG_INIT;

static void once_init(void)
{
    once_created = (tss_create(&once_key, NULL) == thrd_success);
}

void *once_lookup(void)
{
    call_once(&once_guard, once_init);
    if (once_created == 0) {
        return NULL;
    }
    return tss_get(once_key);
}

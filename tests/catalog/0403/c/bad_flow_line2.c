#include <stdlib.h>
#include <threads.h>

static tss_t teardown_key;

int teardown_run(void)
{
    if (tss_create(&teardown_key, free) != thrd_success) {
        return -1;
    }
    (void)tss_set(teardown_key, malloc(64U));
    /* tss_delete calls no destructor: the value of this thread leaks */
    tss_delete(teardown_key);
    return 0;
}

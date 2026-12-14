#include <threads.h>

static tss_t macro_trace_key;

#define TRACE_KEY macro_trace_key
#define TRACE_ON() (tss_create(&TRACE_KEY, NULL) == thrd_success)

int macro_trace(void *record, int verbose)
{
    if (verbose != 0 && !TRACE_ON()) {
        return -1;
    }
    return tss_set(TRACE_KEY, record);   /* not created when verbose == 0 */
}

#include <stdlib.h>
#include <threads.h>

static tss_t line_key;

int line_worker(void *argument)
{
    char *scratch;
    (void)argument;
    if (tss_create(&line_key, NULL) != thrd_success) {
        return -1;
    }
    scratch = malloc(512U);
    (void)tss_set(line_key, scratch);   /* lost when the thread ends */
    return 0;
}

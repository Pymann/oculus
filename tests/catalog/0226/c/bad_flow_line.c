#include <threads.h>

static tss_t line_key;

int line_start(void *session)
{
    (void)tss_create(&line_key, NULL);   /* failure is ignored */
    return tss_set(line_key, session);
}

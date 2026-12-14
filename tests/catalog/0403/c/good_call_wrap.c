#include <stdlib.h>
#include <threads.h>

struct wrap_session { char *name; };

static tss_t wrap_key;

static void wrap_release(void *value)
{
    struct wrap_session *session = value;
    free(session->name);
    free(session);
}

int wrap_init(void)
{
    return tss_create(&wrap_key, wrap_release);
}

int wrap_attach(void)
{
    struct wrap_session *session = calloc(1U, sizeof *session);
    return (session == NULL) ? -1 : tss_set(wrap_key, session);
}

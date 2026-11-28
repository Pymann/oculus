#include <string.h>
#include <threads.h>

static int work(void *argument)
{
    const char *text = argument;
    return (strchr(text, ' ') != NULL) ? 1 : 0;
}

static void run(char *text)
{
    thrd_t worker = 0;
    if (thrd_create(&worker, &work, text) == thrd_success) {
        (void)thrd_join(worker, NULL);
    }
}

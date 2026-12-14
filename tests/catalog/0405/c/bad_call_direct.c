#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stddef.h>

struct direct_bits { unsigned int opened : 1; unsigned int closed : 1; };

static struct direct_bits direct_state;

static void *direct_opener(void *argument)
{
    (void)argument;
    direct_state.opened = 1U;
    return NULL;
}

static void *direct_closer(void *argument)
{
    (void)argument;
    direct_state.closed = 1U;
    return NULL;
}

void direct_run(void)
{
    pthread_t a;
    pthread_t b;
    (void)pthread_create(&a, NULL, direct_opener, NULL);
    (void)pthread_create(&b, NULL, direct_closer, NULL);
    (void)pthread_join(a, NULL);
    (void)pthread_join(b, NULL);
}

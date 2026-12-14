#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>

static pthread_mutex_t early_lock = PTHREAD_MUTEX_INITIALIZER;
static char early_line[128];

int early_next(FILE *input)
{
    (void)pthread_mutex_lock(&early_lock);
    if (input == NULL) {
        (void)pthread_mutex_unlock(&early_lock);
        return -1;
    }
    if (fgets(early_line, sizeof early_line, input) == NULL) {
        (void)pthread_mutex_unlock(&early_lock);
        return -1;
    }
    (void)pthread_mutex_unlock(&early_lock);
    return 0;
}

#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <unistd.h>

#define MACRO_WITH_LOCK(statement) \
    do { (void)pthread_mutex_lock(&macro_lock); statement; (void)pthread_mutex_unlock(&macro_lock); } while (0)

static pthread_mutex_t macro_lock = PTHREAD_MUTEX_INITIALIZER;
static unsigned int macro_ticks;

void macro_tick(void)
{
    MACRO_WITH_LOCK((void)sleep(1); macro_ticks++);
}

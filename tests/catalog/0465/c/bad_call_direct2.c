#define _POSIX_C_SOURCE 200809L
#include <poll.h>
#include <threads.h>

static mtx_t direct2_lock;
static int direct2_events;

int direct2_wait(int handle)
{
    struct pollfd entry;
    int ready;
    entry.fd = handle;
    entry.events = POLLIN;
    entry.revents = 0;
    (void)mtx_lock(&direct2_lock);
    ready = poll(&entry, 1, -1);
    if (ready > 0) {
        direct2_events++;
    }
    (void)mtx_unlock(&direct2_lock);
    return ready;
}

#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/types.h>

static pthread_mutex_t goto_lock = PTHREAD_MUTEX_INITIALIZER;
static char goto_buffer[512];

ssize_t goto_receive(int socket_handle)
{
    ssize_t received;
    (void)pthread_mutex_lock(&goto_lock);
retry:
    received = recv(socket_handle, goto_buffer, sizeof goto_buffer, 0);
    if (received < 0 && errno == EINTR) {
        goto retry;
    }
    (void)pthread_mutex_unlock(&goto_lock);
    return received;
}

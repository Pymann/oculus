#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sys/socket.h>
#include <sys/types.h>

static pthread_mutex_t nonblock_lock = PTHREAD_MUTEX_INITIALIZER;
static char nonblock_buffer[256];

ssize_t nonblock_poll(int socket_handle)
{
    ssize_t received;
    (void)pthread_mutex_lock(&nonblock_lock);
    received = recv(socket_handle, nonblock_buffer, sizeof nonblock_buffer, MSG_DONTWAIT);
    (void)pthread_mutex_unlock(&nonblock_lock);
    return received;
}

#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sys/socket.h>
#include <sys/types.h>

struct field_connection {
    pthread_mutex_t lock;
    int handle;
    size_t sent;
};

ssize_t field_send(struct field_connection *connection, const void *data, size_t size)
{
    ssize_t written;
    (void)pthread_mutex_lock(&connection->lock);
    written = send(connection->handle, data, size, 0);
    if (written > 0) {
        connection->sent += (size_t)written;
    }
    (void)pthread_mutex_unlock(&connection->lock);
    return written;
}

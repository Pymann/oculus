#define _POSIX_C_SOURCE 200809L
#include <sys/socket.h>
#include <sys/types.h>

struct direct2_reply {
    short status;
    long sequence;
    char flag;
};

ssize_t direct2_answer(int socket_handle, long sequence)
{
    struct direct2_reply reply;
    reply.status = 200;
    reply.sequence = sequence;
    reply.flag = 'y';
    return send(socket_handle, &reply, sizeof reply, 0);
}

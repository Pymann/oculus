/* OC-0080: the sockets API takes every socket address as a struct sockaddr *.
 * Converting between the sockaddr structures is that interface, not a pun.
 * The cast of an int pointer to a float pointer (line 20) is reported. */
#include <netinet/in.h>
#include <sys/socket.h>

int accept_one(int fd) {
    struct sockaddr_storage addr;
    socklen_t len = sizeof addr;
    int client = accept(fd, (struct sockaddr *)&addr, &len);
    if (client >= 0 && addr.ss_family == AF_INET) {
        const struct sockaddr_in *in4 = (const struct sockaddr_in *)&addr;
        return in4->sin_port != 0 ? client : -1;
    }
    return client;
}

float first_as_float(int *values) {
    /* a real pun */
    return *(float *)values;
}

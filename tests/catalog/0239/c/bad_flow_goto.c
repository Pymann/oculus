#define _POSIX_C_SOURCE 200809L
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int goto_send(const char *text)
{
    int result = 0;
    int channel = socket(AF_UNIX, SOCK_STREAM, 0);
    if (strlen(text) == 0U) {
        goto out;
    }
    if (send(channel, text, strlen(text), 0) < 0) {
        result = -1;
    }
out:
    (void)close(channel);
    return result;
}

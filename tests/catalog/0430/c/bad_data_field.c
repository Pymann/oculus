#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>

struct message {
    int code;
    char text[64];
};

void field_relay(int handle)
{
    struct message incoming;
    const ssize_t got = read(handle, incoming.text, sizeof incoming.text - 1U);
    if (got > 0) {
        incoming.text[got] = '\0';
        (void)fprintf(stderr, incoming.text);
    }
}

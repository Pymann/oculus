#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <sys/socket.h>
#include <sys/types.h>

struct helper_frame {
    uint16_t channel;
    uint16_t size;
};

static void helper_fill(struct helper_frame *frame, uint16_t channel, uint16_t size)
{
    frame->channel = channel;
    frame->size = size;
}

int helper_send_frame(int sock, uint16_t channel, uint16_t size)
{
    struct helper_frame frame;
    helper_fill(&frame, channel, size);
    return (int)send(sock, &frame, sizeof frame, 0);
}

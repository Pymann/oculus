#include <stddef.h>

/* A flexible array member: last member, empty brackets. */
struct packet {
    size_t length;
    unsigned char data[];
};

/* A fixed array of one element that is used as such. */
struct pair {
    int values[1];   /* fixed array, only element 0 is used */
};

/* Reads the single element of the pair. */
static int first(const struct pair *pair)
{
    return pair->values[0];
}

/* a configured size that happens to be 1 in this build: not the old trick */
#define RING_SLOTS 1

/* A ring buffer whose size comes from the build configuration. */
struct ring {
    unsigned int count;
    int slots[RING_SLOTS];
};

/* Reads a slot; the index wraps around the configured size. */
static int slot(const struct ring *ring, unsigned int index)
{
    return ring->slots[index % RING_SLOTS];
}

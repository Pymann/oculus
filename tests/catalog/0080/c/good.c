#include <stdint.h>
#include <string.h>

/* A header with two 32-bit fields. */
struct header {
    uint32_t magic;
    uint32_t size;
};

/* The bits of a float are copied, not read through a converted pointer. */
static uint32_t as_word(const float *value)
{
    uint32_t word = 0U;
    memcpy(&word, value, sizeof word);
    return word;
}

/* Any object may be viewed as bytes. */
static const unsigned char *bytes(const struct header *item)
{
    return (const unsigned char *)item;
}

/* A pointer to a structure may be converted to a pointer to its first member. */
static uint32_t first(struct header *item)
{
    return *(uint32_t *)item;   /* pointer to the first member */
}

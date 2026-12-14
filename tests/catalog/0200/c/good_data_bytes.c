#include <string.h>

/* char arrays as byte buffers, initialised element by element */
int bytes_same_tag(const char tag[4])
{
    const char expected[4] = { 'R', 'I', 'F', 'F' };
    return memcmp(tag, expected, sizeof expected) == 0;
}

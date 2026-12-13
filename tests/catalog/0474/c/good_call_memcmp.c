#include <string.h>

int memcmp_magic(const unsigned char *header)
{
    static const char magic[4] = "ELF!";
    return memcmp(header, magic, sizeof magic) == 0;   /* fixed length, no string */
}

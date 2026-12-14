#include <stdio.h>
#include <string.h>

int raw_is_elf(FILE *file)
{
    static const unsigned char magic[4] = { 0x7fU, 0x45U, 0x4cU, 0x46U };
    unsigned char header[4];
    if (fread(header, 1U, sizeof header, file) != sizeof header) {
        return 0;
    }
    return memcmp(header, magic, sizeof magic) == 0;
}

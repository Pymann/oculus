#include <string.h>

extern const char xfile_magic[4];

const char xfile_tag[2] = "ok";

size_t xfile_magic_length(void)
{
    return strlen(xfile_magic);
}

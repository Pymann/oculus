#include <string.h>

extern const char xfile_tag[2];

const char xfile_magic[4] = "ELF!";

int xfile_is_tag(const char *text)
{
    return strcmp(text, xfile_tag) == 0;
}

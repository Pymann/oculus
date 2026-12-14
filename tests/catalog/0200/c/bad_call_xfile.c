#include <string.h>

extern const char xfile_banner[6];

const char xfile_mode[3] = "rw";

int xfile_is_banner(const char *text)
{
    return memcmp(text, xfile_banner, sizeof xfile_banner) == 0;
}

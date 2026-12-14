#include <string.h>

extern const char xfile_mode[3];

const char xfile_banner[6] = "hello";

int xfile_is_mode(const char *text)
{
    return memcmp(text, xfile_mode, sizeof xfile_mode) == 0;
}

#include <string.h>

extern char xfile_name[4];

char xfile_code[2];

void xfile_set_name(void)
{
    (void)strcpy(xfile_name, "toolong");
}

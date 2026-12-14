#include <string.h>

extern char xfile_code[2];

char xfile_name[4];

void xfile_clear_code(void)
{
    (void)memset(xfile_code, 0, 4U);
}

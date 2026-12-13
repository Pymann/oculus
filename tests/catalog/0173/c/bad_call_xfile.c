#include <stdlib.h>

char *xfile_status_text(void);

char *xfile_unit_text(void)
{
    static char unit[] = "ms";
    return unit;
}

void xfile_drop_status(void)
{
    free(xfile_status_text());
}

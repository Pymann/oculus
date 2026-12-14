#include <stdlib.h>

char *xfile_unit_text(void);

char *xfile_status_text(void)
{
    static char status[] = "ready";
    return status;
}

void xfile_drop_unit(void)
{
    char *unit = xfile_unit_text();
    free(unit);
}

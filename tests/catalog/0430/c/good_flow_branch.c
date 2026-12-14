#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void branch_print_id(unsigned int id)
{
    const char *style = getenv("ID_STYLE");
    const char *pattern = "%u\n";
    if ((style != NULL) && (strcmp(style, "hex") == 0)) {
        pattern = "0x%x\n";
    }
    (void)printf(pattern, id);
}

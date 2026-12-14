#include <stdio.h>
#include <stdlib.h>

int scanf_field(const char *record, int *value)
{
    const char *layout = getenv("RECORD_LAYOUT");
    if (layout == NULL) {
        return -1;
    }
    return sscanf(record, layout, value);
}

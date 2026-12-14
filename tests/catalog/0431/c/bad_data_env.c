#include <stdio.h>
#include <stdlib.h>

FILE *env_open_report(void)
{
    const char *name = getenv("REPORT_FILE");
    if (name == NULL) {
        return NULL;
    }
    return fopen(name, "w");
}

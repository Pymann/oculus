#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void unrelated_report(int code)
{
    const char *reason = strerror(code);
    const char *program = getenv("PROGRAM_NAME");
    (void)fprintf(stderr, "%s: %s\n", (program != NULL) ? program : "app", reason);
}

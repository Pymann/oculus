#include <stdio.h>

static void echo_or_default(FILE *stream)
{
    char line[80];
    if (fgets(line, sizeof line, stream) == NULL) {
        (void)snprintf(line, sizeof line, "%s", "<none>");
    }
    (void)puts(line);
}

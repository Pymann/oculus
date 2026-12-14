#include <stdlib.h>

static int verbosity;

void global_configure(void)
{
    const char *text = getenv("APP_VERBOSITY");
    if (text != NULL) {
        verbosity = atoi(text);
    }
}

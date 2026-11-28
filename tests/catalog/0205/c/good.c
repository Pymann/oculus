#include <stdlib.h>
#include <string.h>

static void upper_home(char *buffer, size_t size)
{
    const char *home = getenv("HOME");
    if ((home != NULL) && (strlen(home) < size)) {
        (void)memcpy(buffer, home, strlen(home) + 1U);
        buffer[0] = 'H';
    }
}

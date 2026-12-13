#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void param_scratch(char *pattern, const char *text)
{
    int handle = mkstemp(pattern);
    (void)write(handle, text, strlen(text));
    (void)close(handle);
    (void)unlink(pattern);
}

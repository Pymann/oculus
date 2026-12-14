#define _POSIX_C_SOURCE 200809L
#include <string.h>
#include <unistd.h>

void xfile_emit(int handle, const char *text)
{
    (void)write(handle, text, strlen(text));
}

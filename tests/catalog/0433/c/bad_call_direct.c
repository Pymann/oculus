#include <stdio.h>
#include <wchar.h>

void direct_echo_wide(FILE *stream)
{
    wchar_t line[80];
    if (fgetws(line, 80, stream) == NULL) {
        (void)fputws(line, stdout);
    }
}

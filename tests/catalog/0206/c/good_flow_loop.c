#include <stdio.h>
#include <string.h>

void loop_codes(int last)
{
    for (int code = 1; code <= last; ++code) {
        const char *text = strerror(code);
        (void)printf("%d: %s\n", code, text);
    }
}

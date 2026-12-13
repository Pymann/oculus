#include <stdio.h>

void void_banner(FILE *out)
{
    (void)fputs("ready\n", out);
    (void)fflush(out);
}

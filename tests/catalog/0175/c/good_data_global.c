#include <stdio.h>

static void prompt(void)
{
    (void)fprintf(stdout, "name? ");
    (void)fflush(stdout);
    (void)fputs("(press enter)\n", stderr);
}

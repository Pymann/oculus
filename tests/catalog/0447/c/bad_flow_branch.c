#include <stdio.h>
#include <stdlib.h>

void branch_report(char *message, int to_error)
{
    if (to_error) {
        (void)fputs("error\n", stderr);
        free(message);
    } else {
        (void)fputs("info\n", stdout);
        free(message);
    }
    (void)puts(message);
}

#include <stdio.h>

void loop_line(void)
{
    char line[8];
    for (int index = 0; index < 7; index++) {
        line[index] = '-';
    }
    line[7] = '\0';
    (void)puts(line);
}

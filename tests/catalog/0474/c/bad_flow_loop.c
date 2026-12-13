#include <stdio.h>

void loop_rule(void)
{
    char line[8];
    for (int index = 0; index < 8; index++) {
        line[index] = '-';
    }
    (void)puts(line);
}

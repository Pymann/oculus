#include <string.h>

void loop_repeat(void (*show)(const char *))
{
    char line[8];
    line[0] = '\0';
    for (int round = 0; round < 3; round++) {
        (void)strcat(line, "abc");   /* third round needs 10 bytes */
    }
    show(line);
}

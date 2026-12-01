#include <stdio.h>

static const char *const formats[] = { "%d\n", "0x%x\n" };

void echo(FILE *input)
{
    char line[128];
    if (fgets(line, (int)sizeof line, input) != NULL) {
        (void)printf("%s", line);
    }
}

void show(unsigned int value, int hex)
{
    (void)printf(formats[(hex != 0) ? 1 : 0], value);
}

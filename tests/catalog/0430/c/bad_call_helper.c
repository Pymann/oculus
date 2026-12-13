#include <stdio.h>

static void say(const char *text)
{
    (void)printf(text);
}

void helper_greet(FILE *input)
{
    char name[64];
    if (fgets(name, (int)sizeof name, input) != NULL) {
        say(name);
    }
}

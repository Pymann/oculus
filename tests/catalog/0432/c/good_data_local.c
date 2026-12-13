#include <stdio.h>
#include <string.h>

static char last_of_name(void)
{
    char name[16];
    (void)strcpy(name, "report");
    return name[strlen(name) - 1U];
}

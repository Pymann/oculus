#include <string.h>

#define MACRO_DEFAULT_NAME "configuration"

void macro_reset(void (*show)(const char *))
{
    char name[8];
    (void)strcpy(name, MACRO_DEFAULT_NAME);
    show(name);
}

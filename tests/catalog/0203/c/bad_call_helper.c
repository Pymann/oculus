#include <string.h>

static void put_text(char *target, const char *source)
{
    (void)strcpy(target, source);
}

void helper_name(void (*show)(const char *))
{
    char name[4];
    put_text(name, "oculus");
    show(name);
}

#include <string.h>

/* strncpy stops reading the source at its terminator */
void copy_name(char *target)
{
    char name[4] = "abc";
    (void)strncpy(target, name, 16U);
}

void clear_tail(void (*use)(char *))
{
    char buffer[10];
    (void)memset(buffer + 4, 0, 6U);
    use(buffer);
}

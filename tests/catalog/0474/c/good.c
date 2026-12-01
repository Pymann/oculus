#include <string.h>

size_t code_length(void)
{
    const char code[] = "abc";
    return strlen(code);
}

void copy_name(char target[8], const char *source)
{
    (void)strncpy(target, source, 7U);
    target[7] = '\0';
}

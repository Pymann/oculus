#include <string.h>

size_t code_length(void)
{
    const char code[3] = "abc";   /* no room for the null */
    return strlen(code);
}

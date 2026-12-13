#include <stddef.h>

ptrdiff_t loop_position(const char *text)
{
    static char copy[32];
    char *out = copy;
    while ((*text != '\0') && (out < copy + 31)) {
        *out = *text;
        out++;
        text++;
    }
    *out = '\0';
    return text - copy;   /* text points into the caller's string */
}

ptrdiff_t loop_call(void)
{
    static const char name[] = "oculus";
    return loop_position(name);
}

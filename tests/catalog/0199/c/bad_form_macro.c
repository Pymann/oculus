#include <ctype.h>

#define MACRO_IS_HEX(c) (isxdigit(c) != 0)

int macro_hex_prefix(const char *text)
{
    return MACRO_IS_HEX(text[0]) && MACRO_IS_HEX(text[1]);
}

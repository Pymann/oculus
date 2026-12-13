#include <string.h>

size_t branch_length(int full)
{
    char code[4] = "abc";
    if (full != 0) {
        code[3] = 'd';   /* overwrites the null */
    }
    return strlen(code);
}

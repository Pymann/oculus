#include <string.h>

size_t branch_code(int full)
{
    char code[5] = "abc";
    if (full != 0) {
        code[3] = 'd';   /* code[4] still holds the null */
    }
    return strlen(code);
}

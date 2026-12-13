#include <ctype.h>

/* the int holds a char value: negative for bytes above 127 where char is signed */
int int_first_alpha(const char *name)
{
    int first = name[0];
    return isalpha(first);
}

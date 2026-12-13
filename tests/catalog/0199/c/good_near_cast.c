#include <ctype.h>

struct name_entry {
    char initial;
    int age;
};

int cast_capital(const struct name_entry *item)
{
    return isupper((unsigned char)item->initial);
}

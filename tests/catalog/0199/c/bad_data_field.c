#include <ctype.h>

struct person {
    char initial;
    int age;
};

int field_capital(const struct person *item)
{
    return isupper(item->initial);
}

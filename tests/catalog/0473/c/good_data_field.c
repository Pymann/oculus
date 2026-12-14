#include <string.h>

struct money {
    char code[4];
    int cents;
};

void field_dollar(struct money *item)
{
    (void)strcpy(item->code, "USD");
    item->cents = 0;
}

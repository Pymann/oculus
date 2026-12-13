#include <string.h>

struct currency {
    char code[3];
    int cents;
};

void field_euro(struct currency *item)
{
    (void)strcpy(item->code, "EUR");
    item->cents = 0;
}

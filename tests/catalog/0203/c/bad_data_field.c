#include <string.h>

struct account {
    char name[8];
    int id;
};

void field_default(struct account *item)
{
    (void)strcpy(item->name, "identifier");
    item->id = 0;
}

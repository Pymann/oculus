#include <string.h>

struct account_entry {
    char name[8];
    int id;
};

void field_name(struct account_entry *item)
{
    (void)strcpy(item->name, "admin");
    item->id = 1;
}

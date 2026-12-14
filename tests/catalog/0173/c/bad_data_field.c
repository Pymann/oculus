#include <stdlib.h>
#include <string.h>

struct record {
    int id;
    char name[24];
};

void field_clear(int id)
{
    struct record entry;
    entry.id = id;
    (void)strcpy(entry.name, "unnamed");
    free(entry.name);
}

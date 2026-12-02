#include <stdio.h>

struct record {
    char tag;
    int value;
};

void save(FILE *file, int value)
{
    struct record item;
    item.tag = 'v';
    item.value = value;
    fwrite(&item, sizeof item, 1, file);
}

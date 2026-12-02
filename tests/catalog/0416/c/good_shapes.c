#include <stdio.h>

struct packed_pair {
    int first;
    int second;
};

struct record {
    char tag;
    int value;
};

void save_pair(FILE *file, int first, int second)
{
    struct packed_pair item;    /* no padding */
    item.first = first;
    item.second = second;
    (void)fwrite(&item, sizeof item, 1, file);
}

void save_record(FILE *file, int value)
{
    struct record item = { 0 };
    item.tag = 'v';
    item.value = value;
    (void)fwrite(&item, sizeof item, 1, file);
}

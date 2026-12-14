#include <stdio.h>

struct field_record {
    char tag;
    int value;
};

void field_save_value(FILE *file, int value)
{
    struct field_record record;
    record.tag = 'v';
    record.value = value;
    (void)fwrite(&record.value, sizeof record.value, 1, file);   /* only the int */
}

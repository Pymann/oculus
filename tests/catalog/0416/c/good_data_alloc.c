#include <stdio.h>
#include <stdlib.h>

struct alloc_record {
    char tag;
    int value;
};

int alloc_save(FILE *file, int value)
{
    struct alloc_record *record = calloc(1, sizeof *record);
    if (record == NULL) {
        return -1;
    }
    record->tag = 'c';
    record->value = value;
    (void)fwrite(record, sizeof *record, 1, file);
    free(record);
    return 0;
}

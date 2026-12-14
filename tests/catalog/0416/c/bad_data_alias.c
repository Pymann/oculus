#include <stdio.h>

struct alias_record {
    char tag;
    long value;
};

void alias_save(FILE *file, long value)
{
    struct alias_record record;
    struct alias_record *view = &record;
    view->tag = 'r';
    view->value = value;
    (void)fwrite(view, sizeof *view, 1, file);
}

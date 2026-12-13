#include <stdio.h>

#define MACRO_SAVE(file, object) ((void)fwrite(&(object), sizeof (object), 1, (file)))

struct macro_event {
    char type;
    int when;
};

void macro_log(FILE *file, int when)
{
    struct macro_event event;
    event.type = 't';
    event.when = when;
    MACRO_SAVE(file, event);
}

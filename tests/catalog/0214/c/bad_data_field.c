#include <errno.h>
#include <stdlib.h>

struct field_cursor {
    const char *text;
    double value;
};

int field_next(struct field_cursor *cursor)
{
    char *end = NULL;
    cursor->value = strtod(cursor->text, &end);
    if ((end == cursor->text) || (errno == ERANGE)) {
        return 0;
    }
    cursor->text = end;
    return 1;
}

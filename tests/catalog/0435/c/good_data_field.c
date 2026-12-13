#include <stdio.h>

struct bookmark {
    fpos_t where;
    int line;
};

static int mark_and_return(FILE *stream, struct bookmark *mark)
{
    if (fgetpos(stream, &mark->where) != 0) {
        return -1;
    }
    mark->line = 1;
    (void)getc(stream);
    return fsetpos(stream, &mark->where);
}

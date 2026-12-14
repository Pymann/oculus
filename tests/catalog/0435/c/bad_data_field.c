#include <stdio.h>
#include <string.h>

struct bookmark {
    fpos_t where;
    int line;
};

int field_jump(FILE *stream)
{
    struct bookmark mark;
    (void)memset(&mark, 0, sizeof mark);
    mark.line = 1;
    return fsetpos(stream, &mark.where);
}

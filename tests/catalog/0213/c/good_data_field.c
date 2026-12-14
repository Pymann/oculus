#include <stdio.h>

struct reader {
    FILE *stream;
    int last;
};

static int advance(struct reader *reader)
{
    reader->last = getc(reader->stream);
    return reader->last != EOF;
}

#include <stdio.h>

struct field_reader {
    FILE *stream;
    char last;
};

int field_advance(struct field_reader *reader)
{
    reader->last = (char)getc(reader->stream);
    return reader->last != EOF;
}

#include <stdio.h>

typedef char byte_type;

int alias_read_byte(FILE *stream, byte_type *out)
{
    byte_type value = (byte_type)getc(stream);
    if (value == EOF) {
        return 0;
    }
    *out = value;
    return 1;
}

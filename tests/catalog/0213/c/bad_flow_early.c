#include <stdio.h>

int early_skip_space(FILE *stream)
{
    for (;;) {
        signed char next = (signed char)getc(stream);
        if (next == EOF) {
            return -1;
        }
        if (next != ' ') {
            return next;
        }
    }
}

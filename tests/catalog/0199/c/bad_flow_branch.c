#include <ctype.h>
#include <stdio.h>

int branch_printable(const char *text, int have_text)
{
    int item = EOF;
    if (have_text != 0) {
        item = text[0];
    }
    return isprint(item);
}

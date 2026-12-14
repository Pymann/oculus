#include <ctype.h>
#include <stdio.h>

int branch_visible(const char *text, int have_text)
{
    int item = EOF;
    if (have_text != 0) {
        item = (unsigned char)text[0];
    }
    return isprint(item);
}

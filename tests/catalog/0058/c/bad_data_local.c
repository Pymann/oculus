#include <ctype.h>

void local_capitalise(char *text)
{
    char *scan = text;
    int offset = 0;
    while (scan[offset] == ' ') {
        offset++;
    }
    text[offset] = (char)toupper((unsigned char)text[offset]);
}

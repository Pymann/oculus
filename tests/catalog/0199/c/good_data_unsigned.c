#include <ctype.h>

int unsigned_letters(const unsigned char *text)
{
    int count = 0;
    for (; *text != 0U; text++) {
        if (isalpha(*text) != 0) {
            count++;
        }
    }
    return count;
}

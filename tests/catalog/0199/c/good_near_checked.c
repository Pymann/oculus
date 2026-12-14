#include <ctype.h>

int checked_alpha(char letter)
{
    if (letter < 0) {
        return 0;   /* only the basic character set is accepted */
    }
    return isalpha(letter);
}

#include <ctype.h>

int elem_digits(const char text[16])
{
    int count = 0;
    for (int index = 0; (index < 16) && (text[index] != '\0'); index++) {
        if (isdigit(text[index]) != 0) {
            count++;
        }
    }
    return count;
}

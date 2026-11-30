#include <stdbool.h>

enum colour { RED, GREEN };

int fine(int count, unsigned int total, char letter, bool done, enum colour shade)
{
    unsigned int next = total + 1;        /* non-negative constant with unsigned */
    char upper = letter - 32;             /* char - int */
    char digit = '0' + count;             /* int + char */
    int distance = letter - 'a';          /* char - char */
    int same = (shade == GREEN) && (done == false) && (letter != '\0');
    return (int)next + upper + digit + distance + same + (count * 2);
}

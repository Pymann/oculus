#include <ctype.h>

/* Counts the letters of a string; each character is passed as unsigned char. */
static int count_letters(const char *text)
{
    int count = 0;
    for (int index = 0; text[index] != '\0'; index++) {
        if (isalpha((unsigned char)text[index]) != 0) {
            count++;
        }
    }
    return count;
}

/* item comes from getc: EOF or an unsigned char value. */
static int is_digit(int item)
{
    return isdigit(item);
}

/* A character constant of the basic set fits unsigned char. */
static int is_space_constant(void)
{
    return isspace(' ');
}

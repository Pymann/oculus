#include <ctype.h>
#include <stdio.h>

/* the result of getc is converted to char before the call */
int getc_count_alpha(FILE *file)
{
    int count = 0;
    int item;
    while ((item = getc(file)) != EOF) {
        char letter = (char)item;
        if (isalpha(letter) != 0) {
            count++;
        }
    }
    return count;
}

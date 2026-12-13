#include <ctype.h>
#include <stdio.h>

int getc_count_digits(FILE *file)
{
    int count = 0;
    int item;
    while ((item = getc(file)) != EOF) {
        if (isdigit(item) != 0) {
            count++;
        }
    }
    return count;
}

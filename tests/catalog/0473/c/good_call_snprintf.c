#include <stdio.h>

void snprintf_number(int number, void (*show)(const char *))
{
    char digits[4];
    (void)snprintf(digits, sizeof digits, "%d", number);   /* truncates */
    show(digits);
}

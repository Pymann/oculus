#include <stdio.h>

void wrap_number(void (*show)(const char *))
{
    char digits[4];
    (void)sprintf(digits, "%d", 1234);   /* 4 digits and the null */
    show(digits);
}

#include <stdio.h>
#include <time.h>

void loop_print_years(int first_year, int count)
{
    struct tm moment = { 0 };
    int index;
    moment.tm_mday = 1;
    for (index = 0; index < count; ++index) {
        moment.tm_year = first_year + index - 1900;
        (void)fputs(asctime(&moment), stdout);
    }
}

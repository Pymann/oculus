#include <stdio.h>

void elem_show_header(FILE *input)
{
    char rows[3][80];
    for (int index = 0; index < 3; ++index) {
        if (fgets(rows[index], (int)sizeof rows[index], input) == NULL) {
            return;
        }
    }
    (void)printf(rows[0]);
}

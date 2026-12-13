#include <stdio.h>

void precision_tag(void)
{
    const char tag[3] = "abc";
    (void)printf("%.3s\n", tag);   /* reads at most 3 characters */
}

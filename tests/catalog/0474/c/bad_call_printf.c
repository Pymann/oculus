#include <stdio.h>

void printf_tag(void)
{
    const char tag[3] = "abc";
    (void)printf("%s\n", tag);
}

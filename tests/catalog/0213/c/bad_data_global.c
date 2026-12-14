#include <stdio.h>

char global_last_char;

int global_pull(void)
{
    global_last_char = (char)getchar();
    return EOF != global_last_char;
}

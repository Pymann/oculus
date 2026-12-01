/* System headers use extensions internally; that is not the project's code. */
#include <stdio.h>

int main(void)
{
    return puts("ok") < 0;
}

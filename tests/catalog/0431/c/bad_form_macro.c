#include <stdio.h>

#define CONSOLE_DEVICE "/dev/console"

FILE *macro_open_console(void)
{
    return fopen(CONSOLE_DEVICE, "w");
}

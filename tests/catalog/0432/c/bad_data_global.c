#include <stdio.h>
#include <string.h>

char global_command[256];

int global_next_command(void)
{
    if (fgets(global_command, (int)sizeof global_command, stdin) == NULL) {
        return 0;
    }
    global_command[strlen(global_command) - 1U] = '\0';
    return 1;
}

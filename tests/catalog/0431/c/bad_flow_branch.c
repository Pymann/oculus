#include <stdio.h>

FILE *branch_open_output(int interactive)
{
    const char *target = "session.log";
    if (interactive != 0) {
        target = "/dev/tty";
    }
    return fopen(target, "w");
}

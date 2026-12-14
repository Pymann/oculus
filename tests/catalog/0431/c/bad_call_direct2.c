#include <stdio.h>

int direct2_read_from_terminal(void)
{
    if (freopen("/dev/tty", "r", stdin) == NULL) {
        return -1;
    }
    return getchar();
}

#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>

int loop_set_slots(int count)
{
    int index;
    for (index = 0; index < count; index++) {
        char entry[32];
        (void)snprintf(entry, sizeof entry, "SLOT%d=on", index);
        if (putenv(entry) != 0) {
            return -1;
        }
    }
    return 0;
}

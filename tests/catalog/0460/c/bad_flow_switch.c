#define _GNU_SOURCE
#include <stdlib.h>
#include <unistd.h>

void switch_drop(int mode, uid_t user, gid_t group)
{
    switch (mode) {
    case 0:
        if (setuid(user) != 0) {
            abort();
        }
        break;
    case 1:
        setegid(group);
        break;
    default:
        break;
    }
}

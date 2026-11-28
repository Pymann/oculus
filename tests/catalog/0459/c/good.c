#define _GNU_SOURCE
#include <unistd.h>

static int drop(uid_t user, gid_t group)
{
    int result = -1;
    if (setgid(group) == 0) {
        result = setuid(user);
    }
    return result;
}

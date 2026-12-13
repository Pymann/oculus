#define _GNU_SOURCE
#include <unistd.h>

void setreuid_drop(uid_t user, gid_t group)
{
    if (setregid(group, group) != 0) {
        _exit(1);
    }
    setreuid(user, user);
}

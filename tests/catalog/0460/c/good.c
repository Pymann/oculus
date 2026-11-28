#define _GNU_SOURCE
#include <unistd.h>

_Noreturn void fail(void);

static void drop(uid_t user, gid_t group)
{
    if ((setgid(group) != 0) || (setuid(user) != 0)) {
        fail();
    }
}

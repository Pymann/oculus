#define _GNU_SOURCE
#include <stdlib.h>
#include <unistd.h>

static void verify_drop(uid_t user)
{
    if ((setuid(user) != 0) || (getuid() != user) || (geteuid() != user)) {
        abort();
    }
}

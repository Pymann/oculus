#define _GNU_SOURCE
#include <unistd.h>

static int wrap_become(uid_t user)
{
    return setuid(user);
}

void wrap_start(uid_t user)
{
    (void)wrap_become(user);
    (void)execl("/usr/bin/worker", "worker", (char *)0);
}

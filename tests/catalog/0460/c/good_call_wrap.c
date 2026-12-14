#define _GNU_SOURCE
#include <stdlib.h>
#include <unistd.h>

static int wrap_become(uid_t user)
{
    return setuid(user);
}

static void wrap_start(uid_t user)
{
    if (wrap_become(user) != 0) {
        abort();
    }
}

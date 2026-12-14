#define _GNU_SOURCE
#include <stdlib.h>
#include <unistd.h>

static void local_drop(uid_t user)
{
    int result = setuid(user);
    if (result != 0) {
        abort();
    }
}

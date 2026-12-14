#define _GNU_SOURCE
#include <unistd.h>

int local_run_as(uid_t user)
{
    int result = setuid(user);
    return execl("/usr/bin/worker", "worker", (char *)0);
}

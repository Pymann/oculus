#define _GNU_SOURCE
#include <stdlib.h>
#include <unistd.h>

void branch_drop(uid_t user, int strict)
{
    int result = setuid(user);
    if (strict) {
        if (result != 0) {
            abort();
        }
    }
    (void)execl("/usr/bin/worker", "worker", (char *)0);
}

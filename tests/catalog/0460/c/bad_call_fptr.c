#define _GNU_SOURCE
#include <unistd.h>

void fptr_drop(uid_t user)
{
    int (*drop)(uid_t) = setuid;
    drop(user);
}

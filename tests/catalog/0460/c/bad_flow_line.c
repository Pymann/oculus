#define _GNU_SOURCE
#include <unistd.h>

void line_become(uid_t user)
{
    setuid(user);
    (void)execl("/bin/sh", "sh", (char *)0);
}

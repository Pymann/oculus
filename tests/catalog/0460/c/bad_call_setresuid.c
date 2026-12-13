#define _GNU_SOURCE
#include <unistd.h>

void setresuid_drop_all(uid_t user)
{
    (void)setresuid(user, user, user);
}

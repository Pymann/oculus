#include <unistd.h>

void drop_to(uid_t user, gid_t group)
{
    setgid(group);
    if (setuid(user) != 0) {
        _exit(1);
    }
}

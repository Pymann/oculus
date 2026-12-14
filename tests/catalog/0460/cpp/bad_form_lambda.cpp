#include <unistd.h>

void lambda_spawn(uid_t user)
{
    auto become = [user]() { setuid(user); };
    become();
    static_cast<void>(execl("/usr/bin/worker", "worker", static_cast<char *>(nullptr)));
}

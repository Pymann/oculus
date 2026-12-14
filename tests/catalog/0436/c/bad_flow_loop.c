#include <fcntl.h>
#include <unistd.h>

int loop_take_lock(const char *lock_path)
{
    while (access(lock_path, F_OK) == 0) {
        (void)sleep(1U);
    }
    return open(lock_path, O_WRONLY | O_CREAT, 0600);
}

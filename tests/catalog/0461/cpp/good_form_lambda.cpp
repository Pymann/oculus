#include <fcntl.h>
#include <unistd.h>

static void child_logs(const char *path)
{
    const int handle = open(path, O_WRONLY | O_APPEND);
    auto child_work = [handle]() {
        (void)write(handle, "child\n", 6U);
        _exit(0);
    };
    if (fork() == 0) {
        child_work();
    }
    (void)close(handle);
}

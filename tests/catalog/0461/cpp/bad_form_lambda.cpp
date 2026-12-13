#include <fcntl.h>
#include <unistd.h>

void lambda_run(const char *path)
{
    const int handle = open(path, O_WRONLY | O_APPEND);
    auto say = [handle](const char *text, unsigned length) { (void)write(handle, text, length); };
    if (fork() == 0) {
        (void)write(handle, "child\n", 6U);
        _exit(0);
    }
    say("parent\n", 7U);
    (void)close(handle);
}

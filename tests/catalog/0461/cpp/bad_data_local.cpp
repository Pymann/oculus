#include <fcntl.h>
#include <string>
#include <unistd.h>

void local_log(const std::string &path)
{
    const int handle = open(path.c_str(), O_WRONLY | O_APPEND);
    const pid_t child = fork();
    const std::string text = (child == 0) ? "child\n" : "parent\n";
    if (child == 0) {
        (void)write(handle, text.data(), text.size());
        _exit(0);
    }
    (void)write(handle, text.data(), text.size());
    (void)close(handle);
}

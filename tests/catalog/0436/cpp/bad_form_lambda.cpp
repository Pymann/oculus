#include <fcntl.h>
#include <unistd.h>

int lambda_open(const char *path)
{
    auto exists = [path]() { return access(path, F_OK) == 0; };
    if (exists()) {
        return -1;
    }
    return open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
}

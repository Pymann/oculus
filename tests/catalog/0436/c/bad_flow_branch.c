#include <fcntl.h>
#include <unistd.h>

int branch_open_log(const char *path)
{
    if (access(path, W_OK) != 0) {
        return -1;
    } else {
        return open(path, O_WRONLY | O_APPEND);
    }
}

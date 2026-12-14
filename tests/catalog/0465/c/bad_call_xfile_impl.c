#define _POSIX_C_SOURCE 200809L
#include <sys/types.h>
#include <sys/wait.h>

int xfile_reap(pid_t child)
{
    int status = 0;
    if (waitpid(child, &status, 0) < 0) {
        return -1;
    }
    return status;
}

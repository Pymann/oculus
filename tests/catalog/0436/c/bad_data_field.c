#include <fcntl.h>
#include <unistd.h>

struct job {
    const char *output;
    int mode;
};

int field_open_output(const struct job *task)
{
    if (access(task->output, F_OK) == 0) {
        return -1;
    }
    return open(task->output, O_WRONLY | O_CREAT | O_TRUNC, task->mode);
}

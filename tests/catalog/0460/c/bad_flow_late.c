#define _GNU_SOURCE
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

int late_open_log(uid_t user)
{
    int result = setuid(user);
    int log = open("/var/log/worker.log", O_WRONLY | O_APPEND);
    if (result != 0) {
        abort();
    }
    return log;
}

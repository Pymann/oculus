#define _POSIX_C_SOURCE 200809L
#include <unistd.h>

struct helper_status {
    char state;
    int code;
};

static int helper_send(int handle, const struct helper_status *status)
{
    return write(handle, status, sizeof *status) == (ssize_t)sizeof *status ? 0 : -1;
}

int helper_report(int handle, int code)
{
    struct helper_status status;
    status.state = 'e';
    status.code = code;
    return helper_send(handle, &status);
}

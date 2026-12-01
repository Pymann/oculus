#include <errno.h>
#include <unistd.h>

/* read() is not a standard C function; POSIX documents that it sets errno */
int interrupted(int handle, char *buffer)
{
    ssize_t got = read(handle, buffer, 4);
    return (got < 0) && (errno == EINTR);
}

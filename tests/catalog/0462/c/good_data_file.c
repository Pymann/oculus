#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>

static int file_save_counter(uint32_t counter)
{
    int file = open("counter.bin", O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (file < 0) {
        return -1;
    }
    (void)write(file, &counter, sizeof counter);   /* local file, not a socket */
    return close(file);
}

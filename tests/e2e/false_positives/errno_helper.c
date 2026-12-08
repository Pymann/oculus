/* OC-0216: an internal helper that tests errno looks at the errno of its caller.
 * Every call of would_block follows recv or send, so its tests are fresh.
 * retry_later is also called after printf (line 20): its test (line 9) is reported. */
#include <errno.h>
#include <stdio.h>
#include <sys/socket.h>

static int would_block(int r) { return r < 0 && (errno == EAGAIN || errno == EINTR); }
static int retry_later(void) { return errno == EAGAIN; }

int read_byte(int fd, char *c) {
    int r = (int)recv(fd, c, 1, 0);
    if (r <= 0) return would_block(r) ? 0 : -1;
    return 1;
}

int write_byte(int fd, const char *c) {
    int r = (int)send(fd, c, 1, 0);
    if (r <= 0) return would_block(r) || retry_later() ? 0 : -1;
    printf("sent\n");
    return retry_later();
}

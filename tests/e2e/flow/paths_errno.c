/* errno: set to zero before a call that sets it, when errno is tested after. */
#include <errno.h>
#include <stdlib.h>

static long plain_long(const char *text) {
    return strtol(text, NULL, 10);
}

static long reset_long(const char *text) {
    errno = 0;
    return strtol(text, NULL, 10);
}

/* the helper converts without a reset, the caller tests errno */
int read_plain(const char *text, long *out) {
    *out = plain_long(text);
    return errno == 0;
}

/* the caller resets before the helper: nothing to report */
int read_reset_before(const char *text, long *out) {
    errno = 0;
    *out = plain_long(text);
    return errno == 0;
}

/* the helper resets itself: nothing to report */
int read_reset_inside(const char *text, long *out) {
    *out = reset_long(text);
    return errno == 0;
}

/* reset and test on the same condition: nothing to report */
long read_strict(const char *text, int strict) {
    long value;
    if (strict != 0) {
        errno = 0;
    }
    value = strtol(text, NULL, 10);
    if ((strict != 0) && (errno == ERANGE)) {
        return -1;
    }
    return value;
}

/* reset only on one branch, tested on both */
long read_branch(const char *text, int hex) {
    long value;
    if (hex == 0) {
        errno = 0;
    }
    value = strtol(text, NULL, 10);
    if (errno == ERANGE) {
        return -1;
    }
    return value;
}

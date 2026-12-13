#include <errno.h>
#include <stdio.h>

/* ftell sets errno on failure, but a stale value is not cleared first */
long direct_position(FILE *stream)
{
    long where = ftell(stream);
    if ((where < 0L) && (errno == ESPIPE)) {
        return 0L;
    }
    return where;
}

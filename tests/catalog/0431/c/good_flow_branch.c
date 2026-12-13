#include <stdio.h>

static FILE *open_output(int verbose)
{
    const char *target = "session.log";
    if (verbose != 0) {
        target = "session_verbose.log";
    }
    return fopen(target, "w");
}

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

/* the trace output is a library call between the reset and the conversion */
double branch2_ratio(const char *text, int verbose)
{
    double ratio;
    errno = 0;
    if (verbose != 0) {
        (void)fprintf(stderr, "converting %s\n", text);
    }
    ratio = strtod(text, NULL);
    if (errno != 0) {
        return 0.0;
    }
    return ratio;
}

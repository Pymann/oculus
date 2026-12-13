#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

/* printf comes between the conversion and the test, and may change errno */
int line_show(const char *text)
{
    long long value;
    errno = 0;
    value = strtoll(text, NULL, 10);
    (void)printf("value: %lld\n", value);
    return errno == 0;
}

#include <errno.h>
#include <stdlib.h>

static const char *skip_blanks(const char *text)
{
    while ((*text == ' ') || (*text == '\t')) {
        text++;
    }
    return text;
}

/* a call of the program's own function after the reset keeps errno at zero */
int owncall_read(const char *text, long *out)
{
    const char *start;
    errno = 0;
    start = skip_blanks(text);
    *out = strtol(start, NULL, 10);
    return errno == 0;
}

#include <errno.h>
#include <wchar.h>

long direct_wide(const wchar_t *text)
{
    wchar_t *end = NULL;
    long value;
    errno = 0;
    value = wcstol(text, &end, 10);
    if (end == text) {
        return 0;
    }
    return value;
}

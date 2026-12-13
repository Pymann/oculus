#include <string.h>
#include <time.h>

int alias_same_text(const struct tm *first, const struct tm *second)
{
    const char *text = asctime(first);
    const char *kept = text;
    const char *other = asctime(second);
    return strcmp(kept, other) == 0;
}

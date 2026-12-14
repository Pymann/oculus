#include <string.h>

int void_ignore(const char *text, int unused)
{
    (void)unused;           /* documents an unused parameter */
    (void)strlen(text);     /* intentionally ignored value */
    return 0;
}

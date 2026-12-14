#include <errno.h>
#include <stdio.h>

/* fopen is not on the standard list of functions that set errno */
int direct_exists(const char *name)
{
    FILE *file = fopen(name, "r");
    if (file == NULL) {
        return (errno == ENOENT) ? 0 : -1;
    }
    (void)fclose(file);
    return 1;
}

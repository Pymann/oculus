#include <stdio.h>
#include <stdlib.h>

void branch_show(int verbose)
{
    const char *home = getenv("HOME");
    if (home == NULL) {
        return;
    }
    if (verbose != 0) {
        const char *shell = getenv("SHELL");
        if (shell != NULL) {
            (void)printf("shell: %s\n", shell);
        }
    }
    (void)printf("home: %s\n", home);
}

#include <string.h>

void branch_mode(int verbose, void (*show)(const char *))
{
    char label[8];
    const char *text = "quiet";
    if (verbose != 0) {
        text = "verbose output";
    }
    (void)strcpy(label, text);
    show(label);
}

#include <string.h>

void branch_label(int verbose, void (*show)(const char *))
{
    char label[8];
    const char *text = "quiet";
    if (verbose != 0) {
        text = "verbose";
    }
    (void)strcpy(label, text);
    show(label);
}

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    const char *pattern = getenv("REPORT_FORMAT");
    if (pattern != NULL) {
        (void)fprintf(stderr, pattern, argc);
    }
    if (argc > 1) {
        (void)printf(argv[1]);
    }
    return 0;
}

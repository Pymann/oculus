#include <stdio.h>

static char banner[128];

void global_load_banner(FILE *input)
{
    if (fgets(banner, (int)sizeof banner, input) == NULL) {
        banner[0] = '\0';
    }
}

void global_print_banner(void)
{
    (void)printf(banner);
}

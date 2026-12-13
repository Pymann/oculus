#include <stdio.h>
#include <stdlib.h>

int xfile_quiet(void);

void xfile_banner(void)
{
    const char *lang = getenv("LANG");
    if ((lang == NULL) || (xfile_quiet() != 0)) {
        return;
    }
    (void)printf("language: %s\n", lang);
}

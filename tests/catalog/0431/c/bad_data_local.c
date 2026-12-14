#include <stdio.h>
#include <string.h>

FILE *local_open_from_stdin(void)
{
    char name[256];
    if (fgets(name, sizeof name, stdin) == NULL) {
        return NULL;
    }
    name[strcspn(name, "\n")] = '\0';
    return fopen(name, "rb");
}

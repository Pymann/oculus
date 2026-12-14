#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static FILE *open_from_stdin(void)
{
    char name[256];
    struct stat info;
    FILE *input;
    if (fgets(name, sizeof name, stdin) == NULL) {
        return NULL;
    }
    name[strcspn(name, "\n")] = '\0';
    input = fopen(name, "rb");
    if (input == NULL) {
        return NULL;
    }
    if ((fstat(fileno(input), &info) != 0) || !S_ISREG(info.st_mode)) {
        (void)fclose(input);
        return NULL;
    }
    return input;
}

#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int rewrite_first_line(const char *path)
{
    char line[64];
    FILE *input = fopen(path, "r");
    if (input == NULL) {
        return -1;
    }
    if (fgets(line, sizeof line, input) == NULL) {
        line[0] = '\0';
    }
    (void)fclose(input);
    FILE *output = fopen(path, "w");
    if (output == NULL) {
        return -1;
    }
    (void)fputs(line, output);
    return fclose(output);
}

int create_new(const char *path)
{
    if (access(path, F_OK) == 0) {
        return -1;
    }
    return open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
}

int open_other(const char *path, const char *fallback)
{
    if (access(path, F_OK) != 0) {
        return -1;
    }
    return open(fallback, O_RDONLY);
}

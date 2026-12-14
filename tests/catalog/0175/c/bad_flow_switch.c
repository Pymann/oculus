#include <stdio.h>

void switch_tag(const char *path, int kind)
{
    FILE *stream = fopen(path, "rb");
    if (stream == NULL) {
        return;
    }
    switch (kind) {
    case 0:
        (void)fputc('A', stream);
        break;
    case 1:
        (void)fputc('B', stream);
        break;
    default:
        break;
    }
    (void)fclose(stream);
}

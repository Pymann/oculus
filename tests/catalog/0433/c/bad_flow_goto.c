#include <stdio.h>

int goto_read_header(FILE *stream, int *version)
{
    char header[32];
    if (fgets(header, sizeof header, stream) == NULL) {
        goto fail;
    }
    if (sscanf(header, "v%d", version) != 1) {
        return -1;
    }
    return 0;
fail:
    (void)fprintf(stderr, "bad header: %s\n", header);
    return -1;
}

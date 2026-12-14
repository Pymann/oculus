#include <stdio.h>

int goto_store(FILE *stream, const char *text)
{
    if (fputs(text, stream) == EOF) {
        (void)fclose(stream);
        goto fail;
    }
    return fclose(stream);
fail:
    (void)clearerr(stream);
    return -1;
}

#include <stdio.h>
#include <string.h>

#define CUT_AT(text, length) ((text)[(length) - 1U] = '\0')

void macro_trim(char *buffer, int size, FILE *stream)
{
    if (fgets(buffer, size, stream) != NULL) {
        CUT_AT(buffer, strlen(buffer));
    }
}

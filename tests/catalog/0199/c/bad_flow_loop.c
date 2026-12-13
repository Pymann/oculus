#include <ctype.h>

void loop_upper(char *text)
{
    for (char *cursor = text; *cursor != '\0'; cursor++) {
        *cursor = (char)toupper(*cursor);
    }
}

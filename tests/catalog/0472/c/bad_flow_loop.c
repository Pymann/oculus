#include <ctype.h>

void loop_upper(void)
{
    char *text = "warning";
    for (char *cursor = text; *cursor != '\0'; ++cursor) {
        *cursor = (char)toupper((unsigned char)*cursor);
    }
}

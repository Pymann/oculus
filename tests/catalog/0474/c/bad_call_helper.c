#include <string.h>

static size_t text_length(const char *text)
{
    return strlen(text);
}

size_t helper_code(void)
{
    const char code[2] = "ok";
    return text_length(code);
}

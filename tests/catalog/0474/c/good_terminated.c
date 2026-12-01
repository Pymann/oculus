#include <string.h>

/* the program writes the terminator before the call */
size_t terminated(void)
{
    char code[3] = "abc";
    code[2] = '\0';
    return strlen(code);
}

/* compared with a bounded function: no terminator needed */
int has_prefix(const char *name)
{
    static const char prefix[4] = "cfg_";
    return strncmp(name, prefix, sizeof prefix) == 0;
}

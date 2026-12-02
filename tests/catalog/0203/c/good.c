#include <string.h>

void set_name(char *target, size_t size, const char *source)
{
    size_t length = strlen(source);
    if (length < size) {
        (void)memcpy(target, source, length + 1U);
    }
}

void short_name(void)
{
    char name[8];
    (void)strcpy(name, "oculus");
    (void)name;
}

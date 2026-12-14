#include <string.h>

int array_is_admin(const char name[8])
{
    const char expected[8] = "admin";
    return memcmp(name, expected, sizeof expected) == 0;
}

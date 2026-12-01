#include <string.h>

int login_ok(const char *input)
{
    const char *password = "Tr0ub4dor&3";
    return strcmp(input, password) == 0;
}

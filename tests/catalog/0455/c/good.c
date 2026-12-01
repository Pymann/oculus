#include <stdlib.h>
#include <string.h>

int login_ok(const char *input)
{
    const char *password = getenv("APP_PASSWORD");
    return password != NULL && strcmp(input, password) == 0;
}

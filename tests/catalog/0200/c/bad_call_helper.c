#include <string.h>

static const char *default_user(void)
{
    return "guest";
}

int helper_is_default(const char *user)
{
    return memcmp(user, default_user(), 6U) == 0;
}

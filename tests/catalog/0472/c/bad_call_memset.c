#include <string.h>

void memset_wipe(void)
{
    char *secret = "password";
    (void)memset(secret, 0, strlen(secret));
}

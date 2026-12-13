#include <stdio.h>
#include <stdlib.h>

static int debug_on(void)
{
    return getenv("APP_DEBUG") != NULL;
}

void helper_greet(void)
{
    const char *user = getenv("USER");
    if (user == NULL) {
        return;
    }
    if (debug_on() != 0) {
        (void)puts("debug output enabled");
    }
    (void)printf("hello %s\n", user);
}

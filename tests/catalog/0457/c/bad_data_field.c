#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>

struct field_setting {
    int flags;
    char text[48];
};

int field_set_home(const char *home)
{
    struct field_setting setting;
    setting.flags = 0;
    (void)snprintf(setting.text, sizeof setting.text, "APP_HOME=%s", home);
    return putenv(setting.text);
}

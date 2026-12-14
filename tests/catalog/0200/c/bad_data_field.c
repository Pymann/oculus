#include <string.h>

struct login {
    char user[16];
    int attempts;
};

int field_matches(struct login *item, const char *name, const unsigned char stored[16])
{
    if (strlen(name) >= sizeof item->user) {
        return 0;
    }
    (void)strcpy(item->user, name);   /* bytes after the null keep old data */
    return memcmp(item->user, stored, sizeof item->user) == 0;
}

#define _POSIX_C_SOURCE 200809L
#include <string.h>
#include <unistd.h>

struct link_entry {
    char target[128];
    size_t length;
};

void field_resolve(struct link_entry *item, const char *path)
{
    ssize_t length = readlink(path, item->target, sizeof item->target - 1U);
    if (length != -1) {
        item->target[length] = '\0';
        item->length = strlen(item->target);
    }
}

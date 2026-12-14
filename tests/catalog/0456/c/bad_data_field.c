#define _POSIX_C_SOURCE 200809L
#include <string.h>
#include <unistd.h>

struct link_info {
    char target[128];
    size_t length;
};

void field_read(struct link_info *item, const char *path)
{
    if (readlink(path, item->target, sizeof item->target - 1U) != -1) {
        item->length = strlen(item->target);
    }
}

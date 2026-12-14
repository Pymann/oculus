#include <string.h>

struct field_request {
    const char *path;
    int flags;
};

void field_prepare(struct field_request *request, const char *dir)
{
    char path[128];
    (void)strncpy(path, dir, sizeof path - 1U);
    path[sizeof path - 1U] = '\0';
    request->path = path;
    request->flags = 0;
}

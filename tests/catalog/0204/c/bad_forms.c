#include <string.h>

struct point {
    int x;
    int y;
};

void copy_point(struct point *out)
{
    struct point origin = { 0, 0 };
    (void)memcpy(out, &origin, 3U * sizeof(int));
}

void clear_tail(void (*use)(char *))
{
    char buffer[10];
    (void)memset(buffer + 4, 0, 8U);
    use(buffer);
}

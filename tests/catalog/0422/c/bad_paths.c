#include <stdio.h>
#include <string.h>

struct node {
    int value;
};

int inverted(const struct node *item)
{
    if (item == NULL) {
        return item->value;
    }
    return 0;
}

void close_log(const char *path)
{
    FILE *log = fopen(path, "a");
    (void)fclose(log);
}

int after_comma(const char *text)
{
    const char *comma = strchr(text, ',');
    return comma[1];
}

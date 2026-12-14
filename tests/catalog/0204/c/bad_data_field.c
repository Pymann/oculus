#include <string.h>

struct device {
    int id;
    char name[8];
};

void field_rename(struct device *item, const char *source)
{
    (void)strncpy(item->name, source, 16U);   /* past the end of the whole structure */
}

#include <stdlib.h>
#include <string.h>

int *fresh(void)
{
    int *value = malloc(sizeof *value);
    if (value == NULL) {
        return NULL;
    }
    *value = 1;
    return value;
}

int after_comma(const char *text)
{
    const char *comma = strchr(text, ',');
    return (comma != NULL) ? comma[1] : 0;
}

int count_commas(const char *text)
{
    int count = 0;
    const char *comma;
    while ((comma = strchr(text, ',')) != NULL) {
        text = comma + 1;
        count++;
    }
    return count;
}

size_t element_size(void)
{
    const int *none = NULL;
    return sizeof *none;
}

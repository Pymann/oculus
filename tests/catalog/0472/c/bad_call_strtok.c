#include <string.h>

size_t strtok_first_length(void)
{
    char *line = "alpha,beta,gamma";
    const char *first = strtok(line, ",");
    return (first != NULL) ? strlen(first) : 0U;
}

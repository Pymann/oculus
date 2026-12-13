#include <stdio.h>
#include <string.h>

void fptr_compare(int left, int right)
{
    char *(*describe)(int) = strerror;
    const char *first = describe(left);
    const char *second = describe(right);
    (void)printf("%s vs %s\n", first, second);
}

#include <stdio.h>
#include <string.h>

void elem_list(int first, int second)
{
    const char *texts[2];
    texts[0] = strerror(first);
    texts[1] = strerror(second);
    (void)printf("%s\n%s\n", texts[0], texts[1]);
}

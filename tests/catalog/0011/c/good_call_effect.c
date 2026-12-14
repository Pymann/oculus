#include <stdio.h>
#include <string.h>

void effect_copy(char *target, const char *source)
{
    strcpy(target, source);   /* result discarded, but the call writes */
    printf("%s\n", target);
}

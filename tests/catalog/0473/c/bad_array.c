#include <string.h>

void greet(void (*show)(const char *))
{
    char word[5];
    (void)strcpy(word, "hello");
    show(word);
}

#include <string.h>

void branch_greet(int formal, void (*show)(const char *))
{
    char word[5];
    if (formal != 0) {
        (void)strcpy(word, "hello");
    } else {
        (void)strcpy(word, "hi");
    }
    show(word);
}

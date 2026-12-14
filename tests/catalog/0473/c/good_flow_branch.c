#include <string.h>

void branch_word(int formal, void (*show)(const char *))
{
    char word[6];
    if (formal != 0) {
        (void)strcpy(word, "hello");
    } else {
        (void)strcpy(word, "hi");
    }
    show(word);
}

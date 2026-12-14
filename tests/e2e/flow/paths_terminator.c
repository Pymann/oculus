/* OC-0474 on the path engine: a local char array read as a string on a path
   where it holds no null.  A terminator written before, a bounded read and a
   strncpy that leaves room are fine. */
#include <stdio.h>
#include <string.h>

size_t overwritten(int full)
{
    char code[4] = "abc";
    if (full != 0) {
        code[3] = 'd';
    }
    return strlen(code);
}

void filled(const char *source)
{
    char name[8];
    (void)strncpy(name, source, sizeof name);
    (void)puts(name);
}

size_t copied(void)
{
    char word[4];
    (void)memcpy(word, "abcd", sizeof word);
    return strlen(word);
}

void formatted(void)
{
    const char tag[3] = "abc";
    (void)printf("%d %s\n", 1, tag);
}

size_t terminated(void)
{
    char code[3] = "abc";
    code[2] = '\0';
    return strlen(code);
}

void bounded(void)
{
    const char tag[3] = "abc";
    (void)printf("%.3s\n", tag);
}

size_t room(const char *source)
{
    char name[8];
    (void)strncpy(name, source, sizeof name - 1);
    name[7] = '\0';
    return strlen(name);
}

size_t padded(void)
{
    char code[5] = "abc";
    code[3] = 'd';
    return strlen(code);
}

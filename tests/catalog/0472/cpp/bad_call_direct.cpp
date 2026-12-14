#include <string.h>

void direct_append(const char *suffix)
{
    char *name = const_cast<char *>("report-2026.txt");
    static_cast<void>(strcat(name, suffix));
}

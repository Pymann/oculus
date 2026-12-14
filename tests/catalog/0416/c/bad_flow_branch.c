#include <stdio.h>
#include <string.h>

struct branch_entry {
    char code;
    double amount;
};

void branch_save(FILE *file, double amount, int fresh)
{
    struct branch_entry entry;
    if (fresh) {
        memset(&entry, 0, sizeof entry);
    }
    entry.code = 'a';
    entry.amount = amount;
    (void)fwrite(&entry, sizeof entry, 1, file);
}

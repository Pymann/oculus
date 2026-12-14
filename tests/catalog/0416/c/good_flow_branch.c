#include <stdio.h>
#include <string.h>

struct branch_entry {
    char code;
    double amount;
};

void branch_save(FILE *file, double amount, int credit)
{
    struct branch_entry entry;
    memset(&entry, 0, sizeof entry);
    if (credit) {
        entry.code = 'c';
        entry.amount = amount;
    } else {
        entry.code = 'd';
        entry.amount = -amount;
    }
    (void)fwrite(&entry, sizeof entry, 1, file);
}

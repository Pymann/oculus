#include <stdio.h>

struct elem_pair {
    char key;
    int value;
};

void elem_save(FILE *file)
{
    struct elem_pair pairs[3];
    int index;
    for (index = 0; index < 3; ++index) {
        pairs[index].key = (char)('a' + index);
        pairs[index].value = index * 10;
    }
    (void)fwrite(pairs, sizeof pairs, 1, file);
}

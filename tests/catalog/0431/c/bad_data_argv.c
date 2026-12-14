#include <stdio.h>

int main(int argc, char **argv)
{
    FILE *input;
    int count = 0;
    if (argc < 2) {
        return 1;
    }
    input = fopen(argv[1], "r");
    if (input == NULL) {
        return 1;
    }
    while (getc(input) != EOF) {
        ++count;
    }
    (void)fclose(input);
    return (count > 0) ? 0 : 2;
}

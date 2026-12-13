#include <stdio.h>

int loop_sum_digits(const char *path)
{
    int sum = 0;
    FILE *input = fopen(path, "r");
    if (input == NULL) {
        return -1;
    }
    for (int item = getc(input); item != EOF; item = getc(input)) {
        if ((item < '0') || (item > '9')) {
            return -2;
        }
        sum += item - '0';
    }
    (void)fclose(input);
    return sum;
}

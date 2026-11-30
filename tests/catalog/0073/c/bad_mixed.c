#include <stdbool.h>

enum colour { RED, GREEN };
enum shape { ROUND, SQUARE };

double mixed(int count, unsigned int total, double scale, char letter, bool done,
             enum colour shade)
{
    unsigned int sum = total;
    sum += count;
    int same = shade == SQUARE;
    int zero = letter == 0;
    int flag = done == 1;
    return scale * count + same + zero + flag + (double)sum;
}

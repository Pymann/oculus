#define HIDDEN __attribute__((unused))   /* never expanded */

int plain(int value)
{
    return value + 1;
}

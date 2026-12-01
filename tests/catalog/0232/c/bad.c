#define KIND(x) _Generic((x), unsigned char: 1, int: 2, default: 0)

int kind(unsigned char low, unsigned char high)
{
    return KIND(low + high);
}

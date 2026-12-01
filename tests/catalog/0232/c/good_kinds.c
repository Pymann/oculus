#define KIND(x) _Generic((x), unsigned int: 1, int: 2, double: 3, default: 0)

int kinds(int left, unsigned int count, double scale, unsigned char low, unsigned char high)
{
    return KIND(left + 1) + KIND(count) + KIND(scale * 2.0) + KIND(5) + KIND((int)(low + high));
}

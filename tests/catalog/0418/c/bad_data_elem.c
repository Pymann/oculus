static int elem_cache[16];

[[reproducible]] int elem_square(int value)
{
    int result = value * value;
    elem_cache[value & 15] = result;
    return result;
}

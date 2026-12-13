static int redecl_calls;

[[reproducible]] int redecl_next(int value);

int redecl_next(int value)
{
    redecl_calls++;
    return value + 1;
}

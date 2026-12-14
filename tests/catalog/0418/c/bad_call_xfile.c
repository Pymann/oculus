int xfile_lookup(int value);

[[reproducible]] int xfile_twice(int value)
{
    return xfile_lookup(value) * 2;
}

bool read_value(int *out);

int read_or_zero()
{
    int value;
    return read_value(&value) ? 1 : 0;   // out-argument: written by the callee
}

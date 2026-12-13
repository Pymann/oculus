static float helper_load_float(const void *source)
{
    return *(const float *)source;
}

float helper_bits_to_float(int bits)
{
    return helper_load_float(&bits);
}

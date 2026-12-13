float plain_bits_to_float(unsigned int word)
{
    return *reinterpret_cast<float *>(&word);
}

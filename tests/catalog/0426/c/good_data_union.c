union union_bits {
    float real;
    unsigned int word;
};

unsigned int union_float_bits(float value)
{
    union union_bits bits;
    bits.real = value;
    return bits.word;   /* same size, implementation-defined in C */
}

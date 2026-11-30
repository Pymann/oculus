enum { buffer_size = 16 };

unsigned int mask(unsigned int value)
{
    unsigned int low = value & 0x0FU;
    unsigned int shifted = value << 2U;
    unsigned int constant_mask = value & 0x0F;   /* non-negative constant */
    return low | shifted | constant_mask | (unsigned int)buffer_size;
}

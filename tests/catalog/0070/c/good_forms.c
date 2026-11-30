enum { limit = 8 };

unsigned int forms(unsigned int bits, int number)
{
    unsigned int a = bits << 3;           /* non-negative constant shift */
    unsigned int b = ~bits;
    int c = -number;
    int d = number + limit;               /* anonymous enum constant */
    unsigned int e = bits & 0xFF;
    return a + b + (unsigned int)(c + d) + e;
}

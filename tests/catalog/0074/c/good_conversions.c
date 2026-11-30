enum colour { RED, GREEN };

unsigned int widen(int value, enum colour shade)
{
    char first = (char)65;
    char second = (char)'B';
    int number = (int)shade;
    (void)first;
    (void)second;
    return (unsigned int)value + (unsigned int)number;
}

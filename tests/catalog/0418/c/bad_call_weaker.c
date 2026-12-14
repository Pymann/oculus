[[reproducible]] int weaker_base(int value);

[[unsequenced]] int weaker_double(int value)
{
    return weaker_base(value) * 2;
}

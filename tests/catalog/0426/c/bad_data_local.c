float local_clear_sign(float value)
{
    *(unsigned int *)&value &= 0x7fffffffu;
    return value;
}

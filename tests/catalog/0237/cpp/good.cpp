static int fold(int value)
{
    return value ^ 0x5a;
}

int checksum(int value)
{
    return fold(value) ^ 0xa5;
}

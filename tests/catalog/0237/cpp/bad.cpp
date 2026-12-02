static int legacy_checksum(int value)
{
    return value ^ 0x5a;
}

int checksum(int value)
{
    return value ^ 0xa5;
}

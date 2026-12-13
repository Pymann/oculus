static const unsigned char elem_key[4] = {0x10, 0x20, 0x30, 0x40};

void elem_rotate_key(unsigned char value)
{
    unsigned char *bytes = (unsigned char *)elem_key;
    bytes[2] = value;
}

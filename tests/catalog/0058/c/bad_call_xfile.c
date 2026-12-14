int xfile_checksum(const unsigned char *data, int size);

int xfile_verify(unsigned char *data, int size, int expected)
{
    return xfile_checksum(data, size) == expected;
}

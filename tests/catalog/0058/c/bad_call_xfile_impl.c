int xfile_checksum(const unsigned char *data, int size)
{
    int sum = 0;
    for (int index = 0; index < size; index++) {
        sum += data[index];
    }
    return sum;
}

typedef int block_t[8];

int checksum(const block_t block);

int alias_checksum(void)
{
    int partial[5] = { 0 };
    return checksum(partial);
}

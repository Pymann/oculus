int checksum(int value);

int spare_checksum(int value)
{
    return value + 1;
}

int main()
{
    return checksum(1);
}

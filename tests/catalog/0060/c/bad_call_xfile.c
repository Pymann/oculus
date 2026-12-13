int xfile_increment(const int *value);

int xfile_next(void)
{
    int value;
    return xfile_increment(&value);
}

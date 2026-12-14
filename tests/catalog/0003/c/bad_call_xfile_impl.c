int *xfile_writable(const int *target)
{
    return (int *)target;
}

void xfile_overwrite(const int *target, int value)
{
    *(int *)target = value;
}

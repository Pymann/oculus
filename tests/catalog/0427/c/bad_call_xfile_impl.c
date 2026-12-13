static const int xfile_current = 1;

const int *xfile_version(void)
{
    return &xfile_current;
}

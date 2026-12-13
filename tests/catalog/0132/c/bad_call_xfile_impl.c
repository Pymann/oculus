extern long xfile_lower[4];

long xfile_upper[4];

int xfile_after(void)
{
    return &xfile_upper[1] > &xfile_lower[3];
}

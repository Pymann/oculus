extern long xfile_upper[4];

long xfile_lower[4];

int xfile_ordered(void)
{
    return xfile_lower < xfile_upper;
}

extern int xfile_right[4];

int xfile_left[4];

long xfile_gap(void)
{
    return xfile_right - xfile_left;
}

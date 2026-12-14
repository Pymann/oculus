extern int xfile_left[4];

int xfile_right[4];

long xfile_back(void)
{
    return &xfile_left[2] - xfile_right;
}

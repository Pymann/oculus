int xfile_bump(int *value);

int xfile_total;

int xfile_mix(void)
{
    return xfile_bump(&xfile_total) - xfile_total;
}

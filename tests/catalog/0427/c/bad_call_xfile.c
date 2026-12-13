const int *xfile_version(void);

void xfile_patch_version(void)
{
    int *writable = (int *)xfile_version();
    *writable = 2;
}

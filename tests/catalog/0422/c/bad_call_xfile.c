int *xfile_lookup(int key);

void xfile_mark(int key)
{
    int *slot = xfile_lookup(key);
    *slot = 1;
}

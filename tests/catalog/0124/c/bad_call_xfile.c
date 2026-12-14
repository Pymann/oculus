int sum8(const int values[8]);

extern int xfile_table[];

int xfile_total(void)
{
    return sum8(xfile_table);
}

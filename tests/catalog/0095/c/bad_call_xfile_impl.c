int xfile_bump(int *value)
{
    *value += 1;
    return *value * (*value = 4);
}

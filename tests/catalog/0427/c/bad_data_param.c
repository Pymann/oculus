int param_bump(const int count)
{
    int *writable = (int *)&count;
    *writable += 1;
    return count;
}

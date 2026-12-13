int alias_bump(int start)
{
    int count = start;
    int *alias = &count;
    return ++*alias + count;
}

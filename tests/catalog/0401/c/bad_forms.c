int beyond(void)
{
    int single = 1;
    int *cursor = &single;
    return cursor[2];
}

int before(void)
{
    int single = 1;
    return *(&single - 1);
}

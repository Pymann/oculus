static int twice(const int *value)
{
    return *value * 2;
}

int fptr_apply(void)
{
    int (*operation)(const int *) = twice;
    int input;
    return operation(&input);
}

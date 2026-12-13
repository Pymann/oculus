static int add_one(const int *counter)
{
    return *counter + 1;
}

int helper_next(void)
{
    int counter;
    return add_one(&counter);
}

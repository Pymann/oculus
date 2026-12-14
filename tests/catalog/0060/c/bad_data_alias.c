int alias_peek(void)
{
    int value;
    const int *view = &value;
    return *view;
}

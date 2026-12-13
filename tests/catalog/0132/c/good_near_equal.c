int equal_same(void)
{
    int first = 1;
    int second = 2;
    return (&first == &second) || (&first != &second);
}

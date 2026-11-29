static int counter;

int next(void)
{
    return ++counter;
}

void reset(void)
{
    int counter = 0;
    (void)counter;
}

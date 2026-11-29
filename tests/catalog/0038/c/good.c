static int counter;

int next(void)
{
    return ++counter;
}

void reset(void)
{
    counter = 0;
}

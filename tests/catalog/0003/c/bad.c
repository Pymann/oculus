static const int limit = 3;

static void widen(double value)
{
    (void)value;
}

void reset(void)
{
    *(int *)&limit = 4;
}

void call_widen(void)
{
    ((void (*)(int))widen)(1);
}

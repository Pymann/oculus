static int counter = 3;

static void widen(double value)
{
    (void)value;
}

void reset(const int *view)
{
    *(int *)&counter = 4;   /* counter itself is not const */
    (void)view;
}

void call_widen(void)
{
    ((void (*)(double))widen)(1.0);   /* its own type */
}

/* The division can only happen with a non-zero divisor. */
int ratio(int total, int parts)
{
    if (parts == 0) {
        return 0;
    }
    return total / parts;
}

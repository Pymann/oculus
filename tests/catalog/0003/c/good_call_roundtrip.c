typedef void (*any_function)(void);

static void scale(double factor)
{
    (void)factor;
}

void roundtrip_call(void)
{
    any_function stored = (any_function)scale;
    ((void (*)(double))stored)(2.0);   /* converted back to its own type */
}

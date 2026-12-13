static const long alias_seed = 42L;

long alias_reseed(long value)
{
    const long *view = &alias_seed;
    long *alias = (long *)view;
    *alias = value;
    return alias_seed;
}

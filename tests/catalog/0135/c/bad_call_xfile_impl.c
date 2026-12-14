void xfile_keep_a(long *value);

static long *xfile_kept_b;

void xfile_keep_b(long *value)
{
    xfile_kept_b = value;
}

long xfile_start_a(long seed)
{
    long state = seed;
    xfile_keep_a(&state);
    return state;
}

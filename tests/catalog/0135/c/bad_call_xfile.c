void xfile_keep_b(long *value);

static long *xfile_kept_a;

void xfile_keep_a(long *value)
{
    xfile_kept_a = value;
}

long xfile_start_b(long seed)
{
    long state = seed;
    xfile_keep_b(&state);
    return state;
}

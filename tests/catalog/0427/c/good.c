static void raise_limit(const int *view)
{
    int *writable = (int *)view;   /* view points to limit, which is not const */
    *writable = 20;
}

static void call(void)
{
    int limit = 10;
    raise_limit(&limit);
}

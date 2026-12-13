static const int *remembered;

static void remember(const int *value)
{
    remembered = value;
}

int helper_track(int start)
{
    int current = start + 1;
    remember(&current);
    return current;
}

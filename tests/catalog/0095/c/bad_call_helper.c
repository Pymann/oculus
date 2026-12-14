static int helper_counter;

static int next_id(void)
{
    helper_counter++;
    return helper_counter;
}

int helper_gap(void)
{
    return next_id() - next_id();
}

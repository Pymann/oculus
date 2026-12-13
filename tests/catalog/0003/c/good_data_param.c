static int param_counter = 0;

static void bump(const int *view)
{
    *(int *)view += 1;   /* the object behind view is not const */
}

int param_next(void)
{
    bump(&param_counter);
    return param_counter;
}
